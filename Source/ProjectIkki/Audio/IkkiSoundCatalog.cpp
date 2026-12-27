#include "Audio/IkkiSoundCatalog.h"

#include "Audio.h"
#include "Components/AudioComponent.h"
#include "Core/IkkiCsv.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiSounds, Log, All);

namespace
{
	/** Colonnes de Sons.csv, dans cet ordre. */
	enum ESoundColumn : int32 { SoundColId, SoundColFile, SoundColVolume, SoundColumnCount };

	TSharedPtr<const FIkkiSample, ESPMode::ThreadSafe> LoadIkkiSample(const FString& FileName)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *IkkiCsv::GetDataPath(FString::Printf(TEXT("Sons/%s"), *FileName))))
		{
			return nullptr;
		}
		FWaveModInfo Info;
		if (!Info.ReadWaveInfo(Bytes.GetData(), Bytes.Num()) || *Info.pBitsPerSample != 16 || *Info.pChannels != 1)
		{
			return nullptr;
		}
		TSharedRef<FIkkiSample, ESPMode::ThreadSafe> Sample = MakeShared<FIkkiSample, ESPMode::ThreadSafe>();
		Sample->SampleRate = *Info.pSamplesPerSec;
		Sample->Samples.SetNumUninitialized(Info.SampleDataSize / sizeof(int16));
		FMemory::Memcpy(Sample->Samples.GetData(), Info.SampleDataStart, Sample->Samples.Num() * sizeof(int16));
		return Sample;
	}
}

void FIkkiSound::SetVolume(float Factor)
{
	if (Player)
	{
		Player->SetVolumeMultiplier(Volume * Factor);
	}
}

void FIkkiSound::SetPitch(float Pitch)
{
	if (Player)
	{
		Player->SetPitchMultiplier(Pitch);
	}
}

void FIkkiSound::Restart()
{
	if (Wave)
	{
		Wave->Restart();
	}
}

void UIkkiSoundCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Sons.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		FEntry Entry;
		if (Fields.Num() >= SoundColumnCount)
		{
			Entry.Sample = LoadIkkiSample(Fields[SoundColFile]);
			Entry.Volume = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[SoundColVolume]) / 100.f);
		}
		if (!Entry.Sample.IsValid())
		{
			UE_LOG(LogIkkiSounds, Warning, TEXT("Sons.csv : ligne ignor\u00E9e (%s), fichier absent ou pas en 16 bits mono"), Fields.IsEmpty() ? TEXT("") : *Fields[0]);
			continue;
		}
		Entries.Add(FName(*Fields[SoundColId]), Entry);
	}
}

FIkkiSound UIkkiSoundCatalog::Create(AActor& Owner, FName SoundId, bool bLoop) const
{
	FIkkiSound Sound;
	const FEntry* Entry = Entries.Find(SoundId);
	if (!Entry)
	{
		return Sound;
	}
	Sound.Volume = Entry->Volume;
	Sound.Wave = NewObject<UIkkiSampleWave>(&Owner);
	Sound.Wave->Setup(Entry->Sample.ToSharedRef(), bLoop);

	Sound.Player = NewObject<UAudioComponent>(&Owner);
	Sound.Player->bAutoActivate = false;
	Sound.Player->bAllowSpatialization = false;
	Sound.Player->SetSound(Sound.Wave);
	Sound.Player->SetupAttachment(Owner.GetRootComponent());
	Sound.Player->RegisterComponent();
	Sound.SetVolume(bLoop ? 0.f : 1.f);
	Sound.Player->Play();
	return Sound;
}
