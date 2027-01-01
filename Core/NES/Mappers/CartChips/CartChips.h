#pragma once
#include "pch.h"
#include "NES/BaseMapper.h"
#include "NES/Mappers/CartChips/model/chipglue.h"

class NesApu;

//The NFX NES Enhancement Chip Family for the original EverDrive N8: NX-2D, NX-SS, NX-3D, NX-3DZ, NX-RAY and NX-FPS, each with NX-AUDIO.
//The chips are described by the C files in model/, which are shared with the project's test core. This class gives them what the console reads and writes.
//SPDX-License-Identifier: GPL-3.0-or-later
class CartChips : public BaseMapper
{
private:
	//The models hold one game at a time. A second console (history viewer) runs on its own thread, so each console keeps the models for a whole frame
	//and swaps its state in when the other one had them.
	static CartChips* _active;
	static std::atomic<CartChips*> _holder;
	bool Hold();
	void Release();

	vector<vector<uint8_t>> _shadow;
	cc_host _host = {};

	uint32_t _nextLine = 0;
	uint32_t _soundClock = 0;
	int16_t _soundLevel = 0;

	int32_t _tilePalette = 0;
	uint8_t _tileLow = 0;
	uint8_t _tileHigh = 0;
	bool _tileValid = false;
	uint8_t _ownSprites = 0;
	uint8_t _spriteHigh = 0;
	bool _spriteOwn = false;

	void Boot();
	__forceinline void Activate()
	{
		if(_holder.load(std::memory_order_relaxed) != this) {
			Hold();
		}
	}
	void UpdateConsoleState();

	uint64_t _savedSum = 0;
	uint64_t _seenSum = 0;
	uint32_t _watchFrames = 0;
	uint32_t _quietChecks = 0;
	uint32_t _waitingChecks = 0;
	static uint64_t GetBatterySum(uint8_t* save, uint32_t size);
	void WatchBattery();

	uint8_t ReadBackground(uint16_t addr, uint32_t cycle, int32_t scanline);
	uint8_t ReadSprite(uint16_t addr);

	static void SetPrg(void* me, int slot, int bank);
	static void SetChr(void* me, int bank);
	static void SetIrq(void* me, int on);

protected:
	uint16_t GetPrgPageSize() override { return 0x4000; }
	uint16_t GetChrPageSize() override { return 0x2000; }
	uint32_t GetWorkRamSize() override { return 0; }
	uint32_t GetSaveRamSize() override { return 0; }
	bool ForceWorkRamSize() override { return true; }
	bool ForceSaveRamSize() override { return true; }
	uint16_t RegisterStartAddress() override { return 0x5000; }
	uint16_t RegisterEndAddress() override { return 0x7FFF; }
	bool AllowRegisterRead() override { return true; }
	bool EnableCpuClockHook() override { return true; }
	bool EnableCustomVramRead() override { return true; }

	void InitMapper() override;
	void LoadBattery() override;

	uint8_t ReadRegister(uint16_t addr) override;
	void WriteRegister(uint16_t addr, uint8_t value) override;

	void Serialize(Serializer& s) override;

public:
	~CartChips();

	void ProcessCpuClock() override;
	void EndFrame() override;
	void OnAfterResetPowerOn() override;
	vector<MapperStateEntry> GetMapperStateEntries() override;
	void SaveBattery() override;
	uint8_t* GetBatteryMemory(uint32_t& size) override;

	uint8_t MapperReadVram(uint16_t addr, MemoryOperationType operationType) override;
	void MapperWriteVram(uint16_t addr, uint8_t value) override;
};
