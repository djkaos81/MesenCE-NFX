#include "pch.h"
#include "NES/Mappers/CartChips/CartChips.h"
#include "NES/NesConsole.h"
#include "NES/NesCpu.h"
#include "NES/BaseNesPpu.h"
#include "NES/APU/NesApu.h"
#include "NES/NesMemoryManager.h"
#include "Shared/Emulator.h"
#include "Shared/BatteryManager.h"
#include "Shared/MessageManager.h"
#include "Utilities/Serializer.h"

CartChips* CartChips::_active = nullptr;
std::atomic<CartChips*> CartChips::_holder = nullptr;

void CartChips::SetPrg(void* me, int slot, int bank)
{
	((CartChips*)me)->SelectPrgPage(slot, bank);
}

void CartChips::SetChr(void* me, int bank)
{
	((CartChips*)me)->SelectChrPage(0, bank);
}

void CartChips::SetIrq(void* me, int on)
{
	NesCpu* cpu = ((CartChips*)me)->_console->GetCpu();
	if(!cpu) {
		return; //the game is being loaded, there is no processor yet
	}
	if(on) {
		cpu->SetIrqSource(IRQSource::External);
	} else {
		cpu->ClearIrqSource(IRQSource::External);
	}
}

void CartChips::Boot()
{
	if(_prgSize == 0 || (_prgSize & (_prgSize - 1)) || _chrRomSize < 0x2000 || (_chrRomSize & (_chrRomSize - 1))) {
		throw std::runtime_error("CartChips: unexpected ROM size");
	}
	SelectPrgPage(0, 0);
	SelectPrgPage(1, -1);
	SelectChrPage(0, 0);

	_host.me = this;
	_host.prg = CartChips::SetPrg;
	_host.chr = CartChips::SetChr;
	_host.irq = CartChips::SetIrq;
	cc_boot(&_host, _romInfo.MapperID, _romInfo.HasBattery, _romInfo.Header.Byte10, _prgRom, _prgSize, _chrRom, _chrRomSize);
}

//Returns false if this console had the models already
bool CartChips::Hold()
{
	if(_holder == this) {
		return false;
	}

	//The other console gives them back at the end of its frame. If it stands still within a frame (debugger), they are taken after a second
	CartChips* expected = nullptr;
	for(int i = 0; !_holder.compare_exchange_strong(expected, this); i++) {
		if(i >= 1000) {
			_holder = this;
			break;
		}
		expected = nullptr;
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}

	if(_active == this) {
		return true;
	}

	int count;
	if(_active) {
		const cc_piece* piece = cc_pieces(&count);
		_active->_shadow.clear();
		for(int i = 0; i < count; i++) {
			_active->_shadow.push_back(vector<uint8_t>((uint8_t*)piece[i].data, (uint8_t*)piece[i].data + piece[i].size));
		}
	}

	_active = this;
	Boot();
	if(!_shadow.empty()) {
		const cc_piece* piece = cc_pieces(&count);
		for(int i = 0; i < count && i < (int)_shadow.size(); i++) {
			memcpy(piece[i].data, _shadow[i].data(), piece[i].size);
		}
		cc_loaded();
		_shadow.clear();
	}
	return true;
}

void CartChips::Release()
{
	CartChips* expected = this;
	_holder.compare_exchange_strong(expected, nullptr);
}

void CartChips::EndFrame()
{
	WatchBattery();
	if(_active == this) {
		//things that go wrong on the console and are easily missed here
		int times;
		while(const char* note = chip_note_next(&times)) {
			MessageManager::Log(string("[NFX] ") + note + " (" + std::to_string(times) + "x)");
		}
	}
	Release();
}

void CartChips::OnAfterResetPowerOn()
{
	Release();
}

//Official names of the NFX NES Enhancement Chip Family. Next to the six final numbers stand test numbers and earlier builds
static std::pair<string, string> GetChipName(uint16_t mapperId)
{
	switch(mapperId) {
		case 747: return { "NX-2D", "Enhanced 2D Graphics Processor" };
		case 746: return { "NX-SS", "Super Scaler Graphics Processor" };
		case 734: return { "NX-3D", "High-Speed Polygon Processor" };
		case 740: return { "NX-3DZ", "Depth-Buffered Polygon Processor" };
		case 716: return { "NX-RAY", "Textured Raycasting Processor" };
		default: return { "NX-FPS", "Sector-Based 3D Graphics Processor" }; //753
	}
}

void CartChips::InitMapper()
{
	Activate(); //already done if there was a saved game to load
	auto chip = GetChipName(_romInfo.MapperID);
	MessageManager::Log("[NFX] " + chip.first + ", " + chip.second + ", with NX-AUDIO, 16-Voice Wavetable Synthesizer");
}

//Shown in the debugger's register viewer
vector<MapperStateEntry> CartChips::GetMapperStateEntries()
{
	auto chip = GetChipName(_romInfo.MapperID);
	return {
		MapperStateEntry("", "NFX NES Enhancement Chip"),
		MapperStateEntry("$5F00-$5F3F", chip.second, chip.first),
		MapperStateEntry("$5400-$55FF", "16-Voice Wavetable Synthesizer", string("NX-AUDIO")),
	};
}

CartChips::~CartChips()
{
	Activate();
	_active = nullptr;
	Release();
}

void CartChips::LoadBattery()
{
	bool taken = Hold();
	uint32_t size;
	uint8_t* save = cc_save(&size);
	if(save && size) {
		_emu->GetBatteryManager()->LoadBattery(".sav", save, size);
	}
	_savedSum = _seenSum = GetBatterySum(save, size);
	if(taken) {
		Release();
	}
}

uint64_t CartChips::GetBatterySum(uint8_t* save, uint32_t size)
{
	uint64_t sum = 14695981039346656037ull;
	for(uint32_t i = 0; save && i < size; i++) {
		sum = (sum ^ save[i]) * 1099511628211ull;
	}
	return sum;
}

//Writes the saved game to the disk while the game runs, 2 seconds after its last change (10 seconds if it never stops changing),
//so that it is not lost when the program or the computer ends without closing the game.  The libretro core has battery files switched off.
void CartChips::WatchBattery()
{
	if(++_watchFrames < 30) {
		return;
	}
	_watchFrames = 0;

	uint32_t size;
	uint8_t* save = GetBatteryMemory(size);
	if(!save) {
		return;
	}

	uint64_t sum = GetBatterySum(save, size);
	_quietChecks = sum == _seenSum ? _quietChecks + 1 : 0;
	_seenSum = sum;
	if(sum == _savedSum) {
		_waitingChecks = 0;
	} else if(_quietChecks >= 4 || ++_waitingChecks >= 20) {
		SaveBattery();
		_savedSum = sum;
		_waitingChecks = 0;
	}
}

void CartChips::SaveBattery()
{
	bool taken = Hold();
	uint32_t size;
	uint8_t* save = cc_save(&size);
	if(save && size) {
		_emu->GetBatteryManager()->SaveBattery(".sav", save, size);
	}
	if(taken) {
		Release();
	}
}

uint8_t* CartChips::GetBatteryMemory(uint32_t& size)
{
	bool taken = Hold();
	uint8_t* save = cc_save(&size);
	if(taken) {
		Release();
	}
	return size ? save : nullptr;
}

void CartChips::UpdateConsoleState()
{
	BaseNesPpu* ppu = _console->GetPpu();
	cc_console(ppu->GetCurrentScanline(), ppu->GetBgPatternAddr() ? 0x10 : 0, ppu->IsBgOrSpritesEnabled() ? 0x18 : 0, ppu->GetFineX(), _console->GetCpu()->GetCycleCount());
}

void CartChips::ProcessCpuClock()
{
	Activate();
	BaseProcessCpuClock();
	UpdateConsoleState();

	//Near dot 337 of each line from -1 to 239 the console begins to prepare the next line; the line interrupt of the chips comes there
	uint32_t position = _console->GetPpu()->GetFrameCycle();
	if(_nextLine > 240 && position < 240 * 341) {
		_nextLine = 0;
	}
	while(_nextLine <= 240 && position >= _nextLine * 341 + 337) {
		cc_line(_console->GetPpu()->IsBgOrSpritesEnabled());
		_nextLine++;
		if(_nextLine == 241) {
			cc_line(-1);
		}
	}

	cc_clock();

	//A sample every 256 clocks of 50 MHz: a CPU cycle lasts 1760/63 of these clocks, a sample 16128/63
	_soundClock += 1760;
	if(_soundClock >= 16128) {
		_soundClock -= 16128;
		//2,048 units are 0.0905 of the console's mixer, a pulse at volume 15 (747 units here) 0.1494
		int16_t level = (int16_t)(cc_sample() * 452 / 2048);
		_console->GetApu()->AddExpansionAudioDelta(AudioChannel::Namco163, level - _soundLevel);
		_soundLevel = level;
	}
}

uint8_t CartChips::ReadRegister(uint16_t addr)
{
	Activate();
	UpdateConsoleState();
	return cc_read(addr, _console->GetMemoryManager()->GetOpenBus());
}

void CartChips::WriteRegister(uint16_t addr, uint8_t value)
{
	Activate();
	UpdateConsoleState();
	cc_write(addr, value);
}

uint8_t CartChips::ReadBackground(uint16_t addr, uint32_t cycle, int32_t scanline)
{
	BaseNesPpu* ppu = _console->GetPpu();
	uint32_t dot = (cycle - 1) & 7;
	if(dot == 0) {
		//Name table read, the first of four for 8 dots. The models answer all of them at once
		uint8_t name = InternalReadVram(addr);
		uint16_t v = ppu->GetVideoRamAddr();
		uint16_t pattern = (name << 4) | (v >> 12 & 7) | ppu->GetBgPatternAddr();
		uint8_t attribute = InternalReadVram(0x23C0 | (v & 0x0C00) | ((v >> 4) & 0x38) | ((v >> 2) & 0x07));
		_tilePalette = (attribute >> (((v >> 4) & 0x04) | (v & 0x02))) & 3;
		_tileLow = cc_chr_read(pattern);
		_tileHigh = cc_chr_read(pattern + 8);

		//Tiles 0 and 1 of a line are read at the end of the line before
		bool ahead = cycle >= 321;
		int32_t line = scanline + (ahead ? 1 : 0);
		int32_t x = ahead ? (cycle - 321) / 8 : (cycle - 1) / 8 + 2;
		_tileValid = line >= 0 && line < 240 && cc_tile(line, x, v, &_tilePalette, &_tileLow, &_tileHigh);
		return name;
	}

	if(!_tileValid) {
		return InternalReadVram(addr);
	}
	switch(dot) {
		case 2: return (_tilePalette & 3) * 0x55;
		case 4: return _tileLow;
		case 6: return _tileHigh;
		default: return InternalReadVram(addr);
	}
}

uint8_t CartChips::ReadSprite(uint16_t addr)
{
	if(!(addr & 0x08)) {
		//Sprites with an even tile number may be drawn by the chip; the places no sprite uses read tile $FF
		uint8_t low = 0;
		_spriteOwn = !(addr & 0x1000) && cc_sprite(_ownSprites, &low, &_spriteHigh);
		if(!(addr & 0x1000)) {
			_ownSprites++;
		}
		if(_spriteOwn) {
			return low;
		}
	} else if(_spriteOwn) {
		return _spriteHigh;
	}
	return InternalReadVram(addr);
}

uint8_t CartChips::MapperReadVram(uint16_t addr, MemoryOperationType operationType)
{
	Activate();
	if(operationType != MemoryOperationType::PpuRenderingRead) {
		if(addr < 0x2000) {
			UpdateConsoleState();
			return cc_port_read(addr);
		}
		return InternalReadVram(addr);
	}

	BaseNesPpu* ppu = _console->GetPpu();
	uint32_t cycle = ppu->GetCurrentCycle();
	int32_t scanline = ppu->GetCurrentScanline();
	if(scanline >= 240 || cycle == 0 || cycle > 336) {
		return InternalReadVram(addr);
	}

	if((cycle <= 256 || cycle >= 321) && ((cycle - 1) & 7)) {
		//The second to fourth read of 8 dots: answered already, the models need not hear of them
		return (cycle > 256 || scanline >= 0) ? ReadBackground(addr, cycle, scanline) : InternalReadVram(addr);
	}

	UpdateConsoleState();
	if(cycle <= 256 || cycle >= 321) {
		if(cycle == 321) {
			cc_sprites_done(_ownSprites);
			_ownSprites = 0;
		}
		return (cycle > 256 || scanline >= 0) ? ReadBackground(addr, cycle, scanline) : InternalReadVram(addr);
	}
	return addr < 0x2000 && scanline >= 0 ? ReadSprite(addr) : InternalReadVram(addr);
}

void CartChips::MapperWriteVram(uint16_t addr, uint8_t value)
{
	if(addr < 0x2000) {
		Activate();
		UpdateConsoleState();
		cc_port_write(addr, value);
	} else {
		InternalWriteVram(addr, value);
	}
}

void CartChips::Serialize(Serializer& s)
{
	bool taken = Hold();
	BaseMapper::Serialize(s);

	SV(_nextLine);
	SV(_soundClock);
	SV(_soundLevel);
	SV(_tilePalette);
	SV(_tileLow);
	SV(_tileHigh);
	SV(_tileValid);
	SV(_ownSprites);
	SV(_spriteHigh);
	SV(_spriteOwn);

	int count;
	const cc_piece* piece = cc_pieces(&count);
	for(int i = 0; i < count; i++) {
		string name = piece[i].name;
		name.erase(name.find_last_not_of(' ') + 1);
		name = "chip" + std::to_string(i) + name;
		s.StreamArray((uint8_t*)piece[i].data, piece[i].size, name.c_str());
	}
	if(!s.IsSaving()) {
		cc_loaded();
	}
	if(taken) {
		Release();
	}
}
