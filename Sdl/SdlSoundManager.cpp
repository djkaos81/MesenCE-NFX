#include "SdlSoundManager.h"
#include "Core/Shared/EmuSettings.h"
#include "Core/Shared/MessageManager.h"
#include "Core/Shared/Audio/SoundMixer.h"
#include "Core/Shared/Emulator.h"

SdlSoundManager::SdlSoundManager(Emulator* emu)
{
	_emu = emu;

	if(InitializeAudio(44100, false)) {
		_emu->GetSoundMixer()->RegisterAudioDevice(this);
	}
}

SdlSoundManager::~SdlSoundManager()
{
	Release();
}

SdlSoundManager* SdlSoundManager::Create(Emulator* emu)
{
	static bool firstLoad = true;
	if(!LoadSdl()) {
		if(firstLoad) {
			MessageManager::Log("[Audio] Could not load SDL2.");
		}
		firstLoad = false;
		return nullptr;
	}

	return new SdlSoundManager(emu);
}

void SdlSoundManager::FillAudioBuffer(void* userData, uint8_t* stream, int len)
{
	SdlSoundManager* soundManager = (SdlSoundManager*)userData;

	soundManager->ReadFromBuffer(stream, len);
}

void SdlSoundManager::Release()
{
	if(_audioDeviceID != 0) {
		Stop();
		SDL_CloseAudioDevice(_audioDeviceID);
	}

	if(_buffer) {
		delete[] _buffer;
		_buffer = nullptr;
		_bufferSize = 0;
	}
}

bool SdlSoundManager::InitializeAudio(uint32_t sampleRate, bool isStereo)
{
	if(SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
		MessageManager::Log("[Audio] Failed to initialize audio subsystem");
		return false;
	}

	int isCapture = 0;

	_sampleRate = sampleRate;
	_isStereo = isStereo;
	_previousLatency = _emu->GetSettings()->GetAudioConfig().AudioLatency;

	int bytesPerSample = 2 * (isStereo ? 2 : 1);
	int32_t requestedByteLatency = (int32_t)((float)(sampleRate * (_previousLatency + MaxCushion)) / 1000.0f * bytesPerSample); //The cushion must always fit in, or the sound would wait forever
	_bufferSize = (int32_t)std::ceil((double)requestedByteLatency * 2 / 0x10000) * 0x10000;
	_buffer = new uint8_t[_bufferSize];
	memset(_buffer, 0, _bufferSize);

	SDL_AudioSpec audioSpec;
	memset(&audioSpec, 0, sizeof(audioSpec));
	audioSpec.freq = sampleRate;
	audioSpec.format = AUDIO_S16SYS; //16-bit samples
	audioSpec.channels = isStereo ? 2 : 1;
	audioSpec.samples = 512; //1024 (21 ms) at a time left too little of a latency of 30 ms
	audioSpec.callback = &SdlSoundManager::FillAudioBuffer;
	audioSpec.userdata = this;

	SDL_AudioSpec obtainedSpec;

	_audioDeviceID = SDL_OpenAudioDevice(_deviceName.empty() ? nullptr : _deviceName.c_str(), isCapture, &audioSpec, &obtainedSpec, 0);
	if(_audioDeviceID == 0 && !_deviceName.empty()) {
		MessageManager::Log("[Audio] Failed opening audio device '" + _deviceName + "', will retry with default device.");
		_audioDeviceID = SDL_OpenAudioDevice(nullptr, isCapture, &audioSpec, &obtainedSpec, 0);
	}

	_writePosition = 0;
	_readPosition = 0;

	_needReset = false;

	return _audioDeviceID != 0;
}

string SdlSoundManager::GetAvailableDevices()
{
	string deviceString;
	for(string device : GetAvailableDeviceInfo()) {
		deviceString += device + std::string("||");
	}
	return deviceString;
}

vector<string> SdlSoundManager::GetAvailableDeviceInfo()
{
	vector<string> deviceList;
	int isCapture = 0;
	int deviceCount = SDL_GetNumAudioDevices(isCapture);

	if(deviceCount == -1) {
		//No devices found
	} else {
		for(int i = 0; i < deviceCount; i++) {
			deviceList.push_back(SDL_GetAudioDeviceName(i, isCapture));
		}
	}

	return deviceList;
}

void SdlSoundManager::SetAudioDevice(string deviceName)
{
	if(deviceName != _deviceName) {
		_deviceName = deviceName;
		_needReset = true;
	}
}

uint32_t SdlSoundManager::GetFill(uint32_t writePosition)
{
	return writePosition >= _readPosition ? (writePosition - _readPosition) : (_bufferSize - _readPosition + writePosition);
}

int32_t SdlSoundManager::GetByteLatency()
{
	uint32_t bytesPerSample = 2 * (_isStereo ? 2 : 1);
	return (int32_t)((float)(_sampleRate * (_previousLatency + _cushion)) / 1000.0f * bytesPerSample);
}

void SdlSoundManager::ReadFromBuffer(uint8_t* output, uint32_t len)
{
	int channels = _isStereo ? 2 : 1;
	uint32_t frameSize = 2 * channels;
	uint32_t fill = GetFill(_writePosition) / frameSize * frameSize;

	if(_refilling) {
		if((int32_t)fill < GetByteLatency()) {
			memset(output, 0, len);
			return;
		}
		_refilling = false;
		_fadeIn = FadeLength;
	}

	uint32_t count = std::min(len, fill);
	uint32_t remainingBytes = _bufferSize - _readPosition;
	if(count < remainingBytes) {
		memcpy(output, _buffer + _readPosition, count);
		_readPosition += count;
	} else {
		memcpy(output, _buffer + _readPosition, remainingBytes);
		memcpy(output + remainingBytes, _buffer, count - remainingBytes);
		_readPosition = count - remainingBytes;
	}

	int16_t* samples = (int16_t*)output;
	int sampleCount = (int)(count / frameSize);
	for(int i = 0; i < sampleCount && _fadeIn > 0; i++, _fadeIn--) {
		for(int j = 0; j < channels; j++) {
			samples[i * channels + j] = (int16_t)(samples[i * channels + j] * (FadeLength - _fadeIn) / FadeLength);
		}
	}
	if(sampleCount > 0) {
		for(int j = 0; j < channels; j++) {
			_lastSample[j] = samples[(sampleCount - 1) * channels + j];
		}
	}

	if(count < len) {
		//Nothing left: never play the old contents of the buffer again
		int missing = (int)((len - count) / frameSize);
		for(int i = 0; i < missing; i++) {
			for(int j = 0; j < channels; j++) {
				samples[(sampleCount + i) * channels + j] = i < FadeLength ? (int16_t)(_lastSample[j] * (FadeLength - i) / FadeLength) : 0;
			}
		}
		_lastSample[0] = _lastSample[1] = 0;
		_bufferUnderrunEventCount++;
		_cushion = std::min(_cushion + CushionStep, MaxCushion);
		_refilling = true;
	}
}

void SdlSoundManager::WriteToBuffer(uint8_t* input, uint32_t len)
{
	if(_writePosition + len < _bufferSize) {
		memcpy(_buffer + _writePosition, input, len);
		_writePosition += len;
	} else {
		int remainingBytes = _bufferSize - _writePosition;
		memcpy(_buffer + _writePosition, input, remainingBytes);
		memcpy(_buffer, ((uint8_t*)input) + remainingBytes, len - remainingBytes);
		_writePosition = len - remainingBytes;
	}
}
void SdlSoundManager::PlayBuffer(int16_t* soundBuffer, uint32_t sampleCount, uint32_t sampleRate, bool isStereo)
{
	uint32_t bytesPerSample = 2 * (isStereo ? 2 : 1);
	uint32_t latency = _emu->GetSettings()->GetAudioConfig().AudioLatency;
	if(_sampleRate != sampleRate || _isStereo != isStereo || _needReset || _previousLatency != latency) {
		if(_needReset || _previousLatency != latency) {
			_cushion = 0;
		}
		Release();
		InitializeAudio(sampleRate, isStereo);
	}

	WriteToBuffer((uint8_t*)soundBuffer, sampleCount * bytesPerSample);

	if((int32_t)GetFill(_writePosition) > GetByteLatency()) {
		//Start playing
		SDL_PauseAudioDevice(_audioDeviceID, 0);
		_playing = true;
	}
}

AudioStatistics SdlSoundManager::GetStatistics()
{
	AudioStatistics stats = BaseSoundManager::GetStatistics();
	stats.ExtraLatency = _cushion;
	return stats;
}

void SdlSoundManager::Pause()
{
	SDL_PauseAudioDevice(_audioDeviceID, 1);
	_playing = false;
}

void SdlSoundManager::Stop()
{
	Pause();

	_readPosition = 0;
	_writePosition = 0;
	_cushion = std::min<uint32_t>(_cushion, 2 * CushionStep); //The next game starts with a part of what was learned
	_refilling = false;
	_fadeIn = 0;
	ResetStats();
}

void SdlSoundManager::ProcessEndOfFrame()
{
	if(_refilling || !_playing) {
		//The latency is not steady until the buffer has filled up. Measured too early, a latency of 200 ms or more looked wrong and the sound was started again and again
		uint32_t underrunCount = _bufferUnderrunEventCount;
		ResetStats();
		_bufferUnderrunEventCount = underrunCount;
	} else {
		ProcessLatency(_readPosition, _writePosition);
	}

	AudioConfig& cfg = _emu->GetSettings()->GetAudioConfig();
	SetAudioDevice(cfg.AudioDevice);

	uint32_t emulationSpeed = _emu->GetSettings()->GetEmulationSpeed();
	if(_averageLatency > 0 && emulationSpeed <= 100 && emulationSpeed > 0 && std::abs(_averageLatency - cfg.AudioLatency - _cushion) > 50) {
		//Latency is way off (over 50ms gap), stop audio & start again
		uint32_t cushion = _cushion;
		Stop();
		_cushion = cushion;
	}
}
