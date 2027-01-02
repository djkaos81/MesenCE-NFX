#pragma once
#include "Sdl/include/Sdl2.h"
#include "Core/Shared/Audio/BaseSoundManager.h"

#include <atomic>

class Emulator;

class SdlSoundManager : public BaseSoundManager
{
public:
	SdlSoundManager(Emulator* emu);
	~SdlSoundManager();

	static SdlSoundManager* Create(Emulator* emu);

	void PlayBuffer(int16_t* soundBuffer, uint32_t bufferSize, uint32_t sampleRate, bool isStereo);
	void Pause();
	void Stop();

	void ProcessEndOfFrame();
	AudioStatistics GetStatistics();

	string GetAvailableDevices();
	void SetAudioDevice(string deviceName);

private:
	vector<string> GetAvailableDeviceInfo();
	bool InitializeAudio(uint32_t sampleRate, bool isStereo);
	void Release();

	static void FillAudioBuffer(void* userData, uint8_t* stream, int len);

	void ReadFromBuffer(uint8_t* output, uint32_t len);
	void WriteToBuffer(uint8_t* output, uint32_t len);

private:
	Emulator* _emu;
	SDL_AudioDeviceID _audioDeviceID;
	string _deviceName;
	bool _needReset = false;

	uint16_t _previousLatency = 0;

	uint8_t* _buffer = nullptr;
	uint32_t _writePosition = 0;
	uint32_t _readPosition = 0;

	//When the sound runs dry (the computer is too slow for a moment), it fades out, waits until enough is there again and fades in.
	//Each time the buffer grows a bit, so that it happens less often.
	static constexpr uint32_t CushionStep = 15;
	static constexpr uint32_t MaxCushion = 90;
	static constexpr int FadeLength = 128;
	std::atomic<uint32_t> _cushion = 0;
	bool _playing = false;
	std::atomic<bool> _refilling = false;
	int _fadeIn = 0;
	int16_t _lastSample[2] = {};

	uint32_t GetFill(uint32_t writePosition);
	int32_t GetByteLatency();
};
