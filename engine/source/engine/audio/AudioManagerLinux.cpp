#include "engine-precompiled-header.h"
#include "AudioManager.h"

#if !defined(WIN32) && !defined(WINDOWS_APP)

// Linux has no FMOD runtime in this repository (the bundled SDK ships Windows
// binaries only). This translation unit provides the same public interface as
// AudioManager.cpp with silent no-op behaviour, so gameplay code can call the
// audio API without linking FMOD. Replace with a real backend later.

namespace longmarch
{
	FMODInstance::FMODInstance()
		: mpStudioSystem(nullptr), mpSystem(nullptr), mnNextChannelId(0)
	{
	}

	FMODInstance::~FMODInstance() = default;

	void FMODInstance::Update()
	{
	}

	AudioManager::AudioManager()
	{
	}

	AudioManager* AudioManager::GetInstance()
	{
		static AudioManager instance;
		return &instance;
	}

	void AudioManager::Update()
	{
	}

	int AudioManager::ErrorCheck(FMOD_RESULT /*result*/)
	{
		return 0;
	}

	int AudioManager::GetSoundChannel(const std::string& /*strSoundName*/)
	{
		return -1;
	}

	void AudioManager::LoadBank(const std::string& /*strBankName*/, FMOD_STUDIO_LOAD_BANK_FLAGS /*flags*/)
	{
	}

	void AudioManager::LoadEvent(const std::string& /*strEventName*/)
	{
	}

	void AudioManager::LoadSound(const std::string& /*strSoundName*/, const fs::path& /*strSoundPath*/, bool /*bLooping*/, bool /*b3d*/, bool /*bStream*/)
	{
	}

	void AudioManager::UnLoadSound(const std::string& /*strSoundName*/)
	{
	}

	void AudioManager::Set3dListenerAndOrientation(const AudioVector3& /*vPos*/, float /*fVolumedB*/)
	{
	}

	int AudioManager::PlaySoundByName(const std::string& /*strSoundName*/, const AudioVector3& /*vPos*/, float /*fVolumedB*/, float /*frequency*/)
	{
		return -1;
	}

	int AudioManager::StopSound(const std::string& /*strSoundName*/)
	{
		return -1;
	}

	void AudioManager::SetSoundFreqency(const std::string& /*strSoundName*/, float /*frequency*/)
	{
	}

	void AudioManager::SetSoundDB(const std::string& /*strSoundName*/, float /*fVolumedB*/)
	{
	}

	void AudioManager::SetSoundVol(const std::string& /*strSoundName*/, float /*vol*/)
	{
	}

	void AudioManager::SetSoundPause(const std::string& /*strSoundName*/, bool /*pause*/)
	{
	}

	void AudioManager::SetSoundMute(const std::string& /*strSoundName*/, bool /*mute*/)
	{
	}

	void AudioManager::PlayEvent(const std::string& /*strEventName*/)
	{
	}

	void AudioManager::StopChannel(int /*nChannelId*/)
	{
	}

	void AudioManager::StopEvent(const std::string& /*strEventName*/, bool /*bImmediate*/)
	{
	}

	void AudioManager::StopAllChannels()
	{
	}

	void AudioManager::PauseAllChannels(bool /*pause*/)
	{
	}

	void AudioManager::SetChannel3dPosition(int /*nChannelId*/, const AudioVector3& /*vPosition*/)
	{
	}

	void AudioManager::SetChannelvolume(int /*nChannelId*/, float /*fVolumedB*/)
	{
	}

	bool AudioManager::IsPlaying(const std::string& /*strSoundName*/)
	{
		return false;
	}

	bool AudioManager::IsPlaying(int /*nChannelId*/)
	{
		return false;
	}

	bool AudioManager::IsEventPlaying(const std::string& /*strEventName*/) const
	{
		return false;
	}

	float AudioManager::dbToVolume(float db)
	{
		return db <= -80.0f ? 0.0f : std::pow(10.0f, db / 20.0f);
	}

	float AudioManager::VolumeTodb(float volume)
	{
		return volume <= 0.0f ? -80.0f : 20.0f * std::log10(volume);
	}

	FMOD_VECTOR AudioManager::VectorToFmod(const AudioVector3& /*vPosition*/)
	{
		return FMOD_VECTOR{0.0f, 0.0f, 0.0f};
	}

	bool AudioManager::FadeIn(int /*fadetime*/)
	{
		return false;
	}

	bool AudioManager::FadeOut(int /*fadetime*/)
	{
		return false;
	}

	void AudioManager::_ON_PAUSE(EventQueue<EngineEventType>::EventPtr /*e*/)
	{
	}
}

#endif
