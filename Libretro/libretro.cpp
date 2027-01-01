//Libretro core made from this fork of MesenCE: NES only, for RetroArch and other libretro frontends.
//The frontend runs the frames, keeps the save files and the save states; nothing is written to disk here.
//SPDX-License-Identifier: GPL-3.0-or-later
#include "pch.h"
#include <sstream>
#include "libretro.h"
#include "Shared/Emulator.h"
#include "Shared/EmuSettings.h"
#include "Shared/KeyManager.h"
#include "Shared/MessageManager.h"
#include "Shared/RenderedFrame.h"
#include "Shared/SaveStateManager.h"
#include "Shared/BaseControlManager.h"
#include "Shared/Audio/SoundMixer.h"
#include "Shared/Interfaces/IAudioDevice.h"
#include "Shared/Interfaces/IKeyManager.h"
#include "Shared/Interfaces/IMessageManager.h"
#include "NES/NesConsole.h"
#include "NES/BaseMapper.h"
#include "NES/NesDefaultVideoFilter.h"
#include "Utilities/FolderUtilities.h"
#include "Utilities/VirtualFile.h"

#ifndef CORE_VERSION
#define CORE_VERSION "1.0.0"
#endif

static retro_environment_t _environment = nullptr;
static retro_video_refresh_t _videoRefresh = nullptr;
static retro_audio_sample_batch_t _audioBatch = nullptr;
static retro_input_poll_t _inputPoll = nullptr;
static retro_input_state_t _inputState = nullptr;
static retro_log_printf_t _log = nullptr;

static constexpr int Width = 256;
static constexpr int Height = 240;
static constexpr int PadKeys = 0x20; //key code of button b of controller p: 1 + p * PadKeys + b

static unique_ptr<Emulator> _emu;
static uint32_t _palette[512] = {};
static uint32_t _picture[Width * Height] = {};
static bool _hasPicture = false;
static bool _hideEdges = false;
static size_t _stateSize = 0;
static vector<int16_t> _audio;

class LibretroKeys : public IKeyManager
{
public:
	uint32_t Pads[2] = {};

	void RefreshState() override {}
	void UpdateDevices() override {}
	bool IsMouseButtonPressed(MouseButton button) override { return false; }
	bool IsKeyPressed(uint16_t keyCode) override
	{
		uint32_t key = keyCode - 1;
		return keyCode && key < 2 * PadKeys && (Pads[key / PadKeys] >> (key % PadKeys) & 1);
	}
	vector<uint16_t> GetPressedKeys() override { return {}; }
	string GetKeyName(uint16_t keyCode) override { return ""; }
	uint16_t GetKeyCode(string keyName) override { return 0; }
	bool SetKeyState(uint16_t scanCode, bool state) override { return false; }
	void ResetKeyState() override { Pads[0] = Pads[1] = 0; }
	void SetDisabled(bool disabled) override {}
};

class LibretroSound : public IAudioDevice
{
public:
	void PlayBuffer(int16_t* samples, uint32_t count, uint32_t sampleRate, bool isStereo) override
	{
		_audio.insert(_audio.end(), samples, samples + count * 2);
	}
	void Stop() override {}
	void Pause() override {}
	void ProcessEndOfFrame() override {}
	string GetAvailableDevices() override { return ""; }
	void SetAudioDevice(string deviceName) override {}
	AudioStatistics GetStatistics() override { return {}; }
};

class LibretroMessages : public IMessageManager
{
public:
	void DisplayMessage(string title, string message) override
	{
		if(_log) {
			_log(RETRO_LOG_INFO, "%s: %s\n", title.c_str(), message.c_str());
		}
		if(title == "Error") { //also on the screen: why a game does not start
			retro_message shown = { message.c_str(), 600 };
			_environment(RETRO_ENVIRONMENT_SET_MESSAGE, &shown);
		}
	}
};

static LibretroKeys _keys;
static LibretroSound _sound;
static LibretroMessages _messages;

static NesConsole* GetNes()
{
	return _emu ? (NesConsole*)_emu->GetConsoleUnsafe() : nullptr;
}

static string GetOption(const char* key)
{
	retro_variable option = { key, nullptr };
	return _environment(RETRO_ENVIRONMENT_GET_VARIABLE, &option) && option.value ? option.value : "";
}

static void ReadOptions()
{
	NesConfig& config = _emu->GetSettings()->GetNesConfig();
	config.RemoveSpriteLimit = GetOption("mesence_nfx_sprite_limit") == "off";
	_hideEdges = GetOption("mesence_nfx_overscan") == "hide 8 lines at top and bottom";
}

static void SetConfig()
{
	EmuSettings* settings = _emu->GetSettings();

	AudioConfig audio = settings->GetAudioConfig();
	audio.SampleRate = 48000;
	audio.DisableDynamicSampleRate = true;
	settings->SetAudioConfig(audio);

	NesConfig nes = settings->GetNesConfig();
	ControllerConfig* ports[2] = { &nes.Port1, &nes.Port2 };
	for(int i = 0; i < 2; i++) {
		uint16_t base = 1 + i * PadKeys;
		KeyMapping& map = ports[i]->Keys.Mapping1;
		ports[i]->Type = ControllerType::NesController;
		map.A = base + RETRO_DEVICE_ID_JOYPAD_A;
		map.B = base + RETRO_DEVICE_ID_JOYPAD_B;
		map.TurboA = base + RETRO_DEVICE_ID_JOYPAD_X;
		map.TurboB = base + RETRO_DEVICE_ID_JOYPAD_Y;
		map.Select = base + RETRO_DEVICE_ID_JOYPAD_SELECT;
		map.Start = base + RETRO_DEVICE_ID_JOYPAD_START;
		map.Up = base + RETRO_DEVICE_ID_JOYPAD_UP;
		map.Down = base + RETRO_DEVICE_ID_JOYPAD_DOWN;
		map.Left = base + RETRO_DEVICE_ID_JOYPAD_LEFT;
		map.Right = base + RETRO_DEVICE_ID_JOYPAD_RIGHT;
		ports[i]->Keys.TurboSpeed = 2;
	}
	for(uint32_t& volume : nes.ChannelVolumes) {
		volume = 100;
	}
	nes.RamPowerOnState = RamState::AllZeros;
	NesDefaultVideoFilter::GetDefaultPalette(nes.UserPalette);
	settings->SetNesConfig(nes);
	NesDefaultVideoFilter::GetFullPalette(_palette, settings->GetNesConfig(), PpuModel::Ppu2C02);
}

static void OnFrame(RenderedFrame& frame)
{
	uint16_t* source = (uint16_t*)frame.FrameBuffer;
	for(int i = 0; i < Width * Height; i++) {
		_picture[i] = _palette[source[i] & 0x1FF];
	}
	_hasPicture = true;
}

RETRO_API unsigned retro_api_version(void) { return RETRO_API_VERSION; }

RETRO_API void retro_set_environment(retro_environment_t callback)
{
	_environment = callback;
	static const retro_variable options[] = {
		{ "mesence_nfx_overscan", "Edges of the picture; show all|hide 8 lines at top and bottom" },
		{ "mesence_nfx_sprite_limit", "Eight sprites on a line, as on the console; on|off" },
		{ nullptr, nullptr }
	};
	callback(RETRO_ENVIRONMENT_SET_VARIABLES, (void*)options);
}

RETRO_API void retro_set_video_refresh(retro_video_refresh_t callback) { _videoRefresh = callback; }
RETRO_API void retro_set_audio_sample(retro_audio_sample_t) {}
RETRO_API void retro_set_audio_sample_batch(retro_audio_sample_batch_t callback) { _audioBatch = callback; }
RETRO_API void retro_set_input_poll(retro_input_poll_t callback) { _inputPoll = callback; }
RETRO_API void retro_set_input_state(retro_input_state_t callback) { _inputState = callback; }

RETRO_API void retro_init(void)
{
	retro_log_callback log = {};
	_log = _environment(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log) ? log.log : nullptr;

	const char* folder = nullptr;
	if(!_environment(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &folder) || !folder) {
		folder = ".";
	}
	FolderUtilities::SetHomeFolder(folder);

	MessageManager::RegisterMessageManager(&_messages);
	_emu.reset(new Emulator());
	_emu->Initialize(false);
	_emu->SetExternalLoop(OnFrame);
	KeyManager::SetSettings(_emu->GetSettings());
	KeyManager::RegisterKeyManager(&_keys);
	_emu->GetSoundMixer()->RegisterAudioDevice(&_sound);
	SetConfig();
}

RETRO_API void retro_deinit(void)
{
	if(_emu) {
		_emu->Release();
		KeyManager::RegisterKeyManager(nullptr);
		KeyManager::SetSettings(nullptr);
		MessageManager::RegisterMessageManager(nullptr);
		_emu.reset();
	}
}

RETRO_API void retro_get_system_info(retro_system_info* info)
{
	*info = {};
	info->library_name = "MesenCE-NFX";
	info->library_version = CORE_VERSION;
	info->valid_extensions = "nes|unf|unif";
}

RETRO_API void retro_get_system_av_info(retro_system_av_info* info)
{
	*info = {};
	info->geometry.base_width = Width;
	info->geometry.base_height = _hideEdges ? Height - 16 : Height;
	info->geometry.max_width = Width;
	info->geometry.max_height = Height;
	info->geometry.aspect_ratio = (float)(Width * 8.0 / 7.0 / info->geometry.base_height);
	info->timing.fps = _emu && _emu->GetConsoleUnsafe() ? _emu->GetFps() : 60.0988;
	info->timing.sample_rate = 48000;
}

RETRO_API void retro_set_controller_port_device(unsigned port, unsigned device)
{
	if(port < 2 && _emu) {
		NesConfig& config = _emu->GetSettings()->GetNesConfig();
		(port ? config.Port2 : config.Port1).Type = device == RETRO_DEVICE_NONE ? ControllerType::None : ControllerType::NesController;
	}
}

RETRO_API bool retro_load_game(const retro_game_info* game)
{
	if(!game || !game->data || !_emu) {
		return false;
	}

	retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
	if(!_environment(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format)) {
		return false;
	}

	static const retro_input_descriptor buttons[] = {
#define PAD(p) \
		{ p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT, "Left" }, { p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT, "Right" }, \
		{ p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP, "Up" }, { p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN, "Down" }, \
		{ p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A, "A" }, { p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_B, "B" }, \
		{ p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_X, "Turbo A" }, { p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_Y, "Turbo B" }, \
		{ p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START, "Start" }, { p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT, "Select" }
		PAD(0), PAD(1),
		{ 0, 0, 0, 0, nullptr }
	};
	_environment(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS, (void*)buttons);

	ReadOptions();
	string name = game->path ? FolderUtilities::GetFilename(game->path, true) : "game.nes";
	if(!_emu->LoadRom(VirtualFile(game->data, game->size, name), VirtualFile())) {
		return false;
	}

	if(_log) {
		std::stringstream messages(MessageManager::GetLog());
		string line, chip;
		while(std::getline(messages, line)) {
			if(line.rfind("[NFX]", 0) == 0) {
				chip = line;
			}
		}
		MessageManager::ClearLog();
		if(!chip.empty()) {
			_log(RETRO_LOG_INFO, "%s\n", chip.c_str());
		}
	}

	_audio.clear();
	_hasPicture = false;
	std::stringstream state;
	_emu->Serialize(state, false, 0);
	_stateSize = (size_t)state.tellp() + 0x10000; //frontends want one size for the whole game
	return true;
}

RETRO_API bool retro_load_game_special(unsigned, const retro_game_info*, size_t) { return false; }

RETRO_API void retro_unload_game(void)
{
	if(_emu) {
		_emu->Stop(false, true, false);
	}
	_stateSize = 0;
}

RETRO_API void retro_reset(void)
{
	if(GetNes()) {
		_emu->Reset();
	}
}

RETRO_API void retro_run(void)
{
	bool changed = false;
	if(_environment(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &changed) && changed) {
		bool before = _hideEdges;
		ReadOptions();
		if(before != _hideEdges) {
			retro_system_av_info info;
			retro_get_system_av_info(&info);
			_environment(RETRO_ENVIRONMENT_SET_GEOMETRY, &info.geometry);
		}
	}

	_inputPoll();
	for(int i = 0; i < 2; i++) {
		uint32_t pad = 0;
		for(int id = 0; id < 16; id++) {
			pad |= (_inputState(i, RETRO_DEVICE_JOYPAD, 0, id) ? 1 : 0) << id;
		}
		_keys.Pads[i] = pad;
	}

	_hasPicture = false;
	_emu->RunExternalFrame();

	int skip = _hideEdges ? 8 : 0;
	_videoRefresh(_hasPicture ? _picture + skip * Width : nullptr, Width, Height - 2 * skip, Width * sizeof(uint32_t));

	size_t count = _audio.size() / 2;
	for(size_t sent = 0; sent < count;) {
		size_t done = _audioBatch(_audio.data() + sent * 2, count - sent);
		if(!done) {
			break;
		}
		sent += done;
	}
	_audio.clear();

	//what would go wrong on the console and is easily missed here (CartChips::EndFrame)
	string log = _log ? MessageManager::GetLog() : "";
	if(!log.empty()) {
		std::stringstream messages(log);
		string line;
		while(std::getline(messages, line)) {
			if(line.rfind("[NFX]", 0) == 0) {
				_log(RETRO_LOG_WARN, "%s\n", line.c_str());
			}
		}
		MessageManager::ClearLog();
	}
}

RETRO_API size_t retro_serialize_size(void) { return _stateSize; }

RETRO_API bool retro_serialize(void* data, size_t size)
{
	std::stringstream out;
	_emu->Serialize(out, false, 0);
	string state = out.str();
	uint32_t length = (uint32_t)state.size();
	if(size < state.size() + 4) {
		return false;
	}
	memcpy(data, &length, 4);
	memcpy((uint8_t*)data + 4, state.data(), state.size());
	memset((uint8_t*)data + 4 + length, 0, size - 4 - length);
	return true;
}

RETRO_API bool retro_unserialize(const void* data, size_t size)
{
	uint32_t length;
	if(size < 4 || (memcpy(&length, data, 4), length > size - 4)) {
		return false;
	}
	std::stringstream in(string((const char*)data + 4, length));
	bool result = _emu->Deserialize(in, SaveStateManager::FileFormatVersion, false) == DeserializeResult::Success;
	_audio.clear();
	return result;
}

RETRO_API void retro_cheat_reset(void) {}
RETRO_API void retro_cheat_set(unsigned, bool, const char*) {}
RETRO_API unsigned retro_get_region(void) { return _emu && _emu->GetRegion() == ConsoleRegion::Pal ? RETRO_REGION_PAL : RETRO_REGION_NTSC; }

RETRO_API void* retro_get_memory_data(unsigned id)
{
	NesConsole* nes = GetNes();
	uint32_t size;
	switch(nes ? id & RETRO_MEMORY_MASK : ~0u) {
		case RETRO_MEMORY_SAVE_RAM: return nes->GetMapper()->GetBatteryMemory(size);
		case RETRO_MEMORY_SYSTEM_RAM: return _emu->GetMemory(MemoryType::NesInternalRam).Memory;
		default: return nullptr;
	}
}

RETRO_API size_t retro_get_memory_size(unsigned id)
{
	NesConsole* nes = GetNes();
	uint32_t size = 0;
	switch(nes ? id & RETRO_MEMORY_MASK : ~0u) {
		case RETRO_MEMORY_SAVE_RAM: return nes->GetMapper()->GetBatteryMemory(size) ? size : 0;
		case RETRO_MEMORY_SYSTEM_RAM: return _emu->GetMemory(MemoryType::NesInternalRam).Size;
		default: return 0;
	}
}

//Asked for by the project's test tools (n8emu.py): this core has the chips' sound
extern "C" RETRO_API int n8snd_on;
int n8snd_on = 1;
