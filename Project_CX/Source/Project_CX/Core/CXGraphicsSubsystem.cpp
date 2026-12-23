// Copyright Epic Games, Inc. All Rights Reserved.

#include "CXGraphicsSubsystem.h"
#include "CXGameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "RHIStats.h"

DEFINE_LOG_CATEGORY_STATIC(LogCXGraphics, Log, All);

namespace CXGfx
{
	// 프리셋 값(기획 3.1 — 가정값, 노트북 실측으로 보정)
	struct FPresetRow
	{
		int32 RenderScale;
		int32 Texture;		// 1~3
		int32 Shadow;		// 1~3
		int32 Lighting;		// 1~3 (반사 단계. GI는 최소 2 — Lumen GI 유지)
		int32 Hidden;		// AA/이펙트/후처리/시야
	};
	const FPresetRow Rows[3] = {
		{ 60,  1, 1, 1, 1 },	// PERFORMANCE
		{ 75,  2, 2, 2, 2 },	// BALANCED
		{ 100, 3, 3, 3, 3 },	// QUALITY
	};

	UGameUserSettings* Settings()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}

	void SetCVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByGameSetting);
		}
	}

	FString GetCVarText(const TCHAR* Name)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			return Var->GetString();
		}
		return TEXT("?");
	}
}

void UCXGraphicsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (IsRunningDedicatedServer() || IsRunningCommandlet())
	{
		return;
	}

	BuildResolutionList();

	UCXGameUserSettings* Settings = UCXGameUserSettings::GetCXGameUserSettings();
	if (!Settings)
	{
		return;
	}
	if (!Settings->IsGraphicsAutoDetectDone())
	{
		RunAutoDetect();
	}
	else
	{
		// 저장된 설정은 그대로 두고, 텍스처 풀 보호 값만 다시 건다
		ApplyProtectiveCVars();
	}
	UE_LOG(LogCXGraphics, Log, TEXT("%s"), *DescribeState());
}

const TCHAR* UCXGraphicsSubsystem::PresetName(ECXGraphicsPreset Preset)
{
	switch (Preset)
	{
	case ECXGraphicsPreset::Performance:	return TEXT("PERFORMANCE");
	case ECXGraphicsPreset::Balanced:		return TEXT("BALANCED");
	case ECXGraphicsPreset::Quality:		return TEXT("QUALITY");
	default:								return TEXT("CUSTOM");
	}
}

int32 UCXGraphicsSubsystem::PoolSizeForTextureLevel(int32 Level)
{
	return Level <= 1 ? 600 : (Level == 2 ? 800 : 1000);
}

void UCXGraphicsSubsystem::ApplyProtectiveCVars()
{
	UGameUserSettings* Settings = CXGfx::Settings();
	if (!Settings)
	{
		return;
	}
	CXGfx::SetCVarInt(TEXT("r.Streaming.LimitPoolSizeToVRAM"), 1);
	CXGfx::SetCVarInt(TEXT("r.Streaming.PoolSize"), PoolSizeForTextureLevel(Settings->GetTextureQuality()));
}

void UCXGraphicsSubsystem::ApplyPreset(ECXGraphicsPreset Preset)
{
	UGameUserSettings* Settings = CXGfx::Settings();
	if (!Settings || Preset == ECXGraphicsPreset::Custom)
	{
		return;
	}
	const CXGfx::FPresetRow& R = CXGfx::Rows[static_cast<int32>(Preset)];
	Settings->SetResolutionScaleValueEx(static_cast<float>(R.RenderScale));
	Settings->SetTextureQuality(R.Texture);
	Settings->SetShadowQuality(R.Shadow);
	Settings->SetGlobalIlluminationQuality(FMath::Max(2, R.Lighting));	// GI sg0/1은 Lumen GI가 꺼지므로 쓰지 않는다
	Settings->SetReflectionQuality(R.Lighting);
	Settings->SetAntiAliasingQuality(R.Hidden);
	Settings->SetVisualEffectQuality(R.Hidden);
	Settings->SetPostProcessingQuality(R.Hidden);
	Settings->SetViewDistanceQuality(R.Hidden);
	Settings->ApplyNonResolutionSettings();
	ApplyProtectiveCVars();
}

ECXGraphicsPreset UCXGraphicsSubsystem::IdentifyPreset() const
{
	for (int32 i = 0; i < 3; ++i)
	{
		const CXGfx::FPresetRow& R = CXGfx::Rows[i];
		if (GetRenderScalePercent() == R.RenderScale && GetTextureLevel() == R.Texture
			&& GetShadowLevel() == R.Shadow && GetLightingLevel() == R.Lighting)
		{
			return static_cast<ECXGraphicsPreset>(i);
		}
	}
	return ECXGraphicsPreset::Custom;
}

int32 UCXGraphicsSubsystem::GetRenderScalePercent() const
{
	if (const UGameUserSettings* Settings = CXGfx::Settings())
	{
		float Normalized = 1.0f, Value = 100.0f, Min = 0.0f, Max = 100.0f;
		Settings->GetResolutionScaleInformationEx(Normalized, Value, Min, Max);
		// 10% 단위로 맞춰 비교/표시
		return FMath::Clamp(FMath::RoundToInt(Value / 10.0f) * 10, 50, 100);
	}
	return 100;
}

void UCXGraphicsSubsystem::SetRenderScalePercent(int32 Percent)
{
	if (UGameUserSettings* Settings = CXGfx::Settings())
	{
		Settings->SetResolutionScaleValueEx(static_cast<float>(FMath::Clamp(Percent, 50, 100)));
		Settings->ApplyNonResolutionSettings();
	}
}

int32 UCXGraphicsSubsystem::GetTextureLevel() const
{
	const UGameUserSettings* Settings = CXGfx::Settings();
	return Settings ? FMath::Clamp(Settings->GetTextureQuality(), 1, 3) : 3;
}

void UCXGraphicsSubsystem::SetTextureLevel(int32 Level)
{
	if (UGameUserSettings* Settings = CXGfx::Settings())
	{
		Settings->SetTextureQuality(FMath::Clamp(Level, 1, 3));
		Settings->ApplyNonResolutionSettings();
		ApplyProtectiveCVars();
	}
}

int32 UCXGraphicsSubsystem::GetShadowLevel() const
{
	const UGameUserSettings* Settings = CXGfx::Settings();
	return Settings ? FMath::Clamp(Settings->GetShadowQuality(), 1, 3) : 3;
}

void UCXGraphicsSubsystem::SetShadowLevel(int32 Level)
{
	if (UGameUserSettings* Settings = CXGfx::Settings())
	{
		Settings->SetShadowQuality(FMath::Clamp(Level, 1, 3));
		Settings->ApplyNonResolutionSettings();
		ApplyProtectiveCVars();
	}
}

int32 UCXGraphicsSubsystem::GetLightingLevel() const
{
	const UGameUserSettings* Settings = CXGfx::Settings();
	return Settings ? FMath::Clamp(Settings->GetReflectionQuality(), 1, 3) : 3;
}

void UCXGraphicsSubsystem::SetLightingLevel(int32 Level)
{
	if (UGameUserSettings* Settings = CXGfx::Settings())
	{
		const int32 L = FMath::Clamp(Level, 1, 3);
		Settings->SetGlobalIlluminationQuality(FMath::Max(2, L));
		Settings->SetReflectionQuality(L);
		Settings->ApplyNonResolutionSettings();
		ApplyProtectiveCVars();
	}
}

int32 UCXGraphicsSubsystem::GetDedicatedVramMB() const
{
	if (FakeVramMB >= 0)
	{
		return FakeVramMB;
	}
	FTextureMemoryStats Stats;
	RHIGetTextureMemoryStats(Stats);
	int64 Bytes = Stats.DedicatedVideoMemory;
	if (Bytes <= 0)
	{
		Bytes = Stats.TotalGraphicsMemory;
	}
	return Bytes > 0 ? static_cast<int32>(Bytes / (1024 * 1024)) : 0;
}

ECXGraphicsPreset UCXGraphicsSubsystem::PresetForVram(int32 VramMB)
{
	// 가정 수치(기획 3.3): 미감지·6GB 미만 PERFORMANCE / 6~10GB BALANCED / 10GB 이상 QUALITY
	if (VramMB <= 0 || VramMB < 6 * 1024)
	{
		return ECXGraphicsPreset::Performance;
	}
	return VramMB < 10 * 1024 ? ECXGraphicsPreset::Balanced : ECXGraphicsPreset::Quality;
}

ECXGraphicsPreset UCXGraphicsSubsystem::RunAutoDetect()
{
	UCXGameUserSettings* Settings = UCXGameUserSettings::GetCXGameUserSettings();
	const int32 Vram = GetDedicatedVramMB();
	const ECXGraphicsPreset Preset = PresetForVram(Vram);
	UE_LOG(LogCXGraphics, Log, TEXT("AutoDetect: adapter='%s' VRAM=%dMB -> %s"), *GRHIAdapterName, Vram, PresetName(Preset));

	ApplyPreset(Preset);

	// 화면: 바탕화면 해상도 + 테두리 없는 창 + 60fps + VSync OFF(기획 9장 확정)
	Settings->SetScreenResolution(Settings->GetDesktopResolution());
	Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
	Settings->SetFrameRateLimit(60.0f);
	Settings->SetVSyncEnabled(false);
	Settings->ApplyResolutionSettings(false);
	Settings->ApplyNonResolutionSettings();
	Settings->ConfirmVideoMode();

	Settings->SetGraphicsAutoDetectDone(true);
	Settings->SaveSettings();
	return Preset;
}

void UCXGraphicsSubsystem::BuildResolutionList()
{
	Resolutions.Reset();
	const UGameUserSettings* Settings = CXGfx::Settings();
	const FIntPoint Desktop = Settings ? Settings->GetDesktopResolution() : FIntPoint(1920, 1080);

	TArray<FIntPoint> Supported;
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Supported);
	for (const FIntPoint& R : Supported)
	{
		if (R.X >= 1280 && R.Y >= 720 && R.X <= Desktop.X && R.Y <= Desktop.Y)
		{
			Resolutions.AddUnique(R);
		}
	}
	if (Resolutions.IsEmpty())
	{
		for (const FIntPoint& R : { FIntPoint(1280, 720), FIntPoint(1600, 900), FIntPoint(1920, 1080) })
		{
			if (R.X <= Desktop.X && R.Y <= Desktop.Y)
			{
				Resolutions.AddUnique(R);
			}
		}
	}
	Resolutions.AddUnique(Desktop);
	Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
}

int32 UCXGraphicsSubsystem::FindResolutionIndex(const FIntPoint& Res)
{
	int32 Index = Resolutions.IndexOfByKey(Res);
	if (Index == INDEX_NONE)
	{
		// 저장된 값이 목록에 없으면(예: 창 크기) 목록에 넣어 둔다
		Resolutions.Add(Res);
		Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
		Index = Resolutions.IndexOfByKey(Res);
	}
	return Index;
}

FString UCXGraphicsSubsystem::DescribeState() const
{
	const UGameUserSettings* Settings = CXGfx::Settings();
	if (!Settings)
	{
		return TEXT("GameUserSettings 없음");
	}
	const FIntPoint Res = Settings->GetScreenResolution();
	return FString::Printf(
		TEXT("[CXGfx] adapter='%s' VRAM=%dMB%s preset=%s res=%dx%d mode=%d fps=%.0f vsync=%d scale=%d%% tex=%d shadow=%d light=%d(GI %d) | r.Streaming.PoolSize=%s LimitPoolSizeToVRAM=%s r.Shadow.Virtual.MaxPhysicalPages=%s r.ScreenPercentage=%s"),
		*GRHIAdapterName, GetDedicatedVramMB(), FakeVramMB >= 0 ? TEXT("(FAKE)") : TEXT(""),
		PresetName(IdentifyPreset()), Res.X, Res.Y, static_cast<int32>(Settings->GetFullscreenMode()),
		Settings->GetFrameRateLimit(), Settings->IsVSyncEnabled() ? 1 : 0, GetRenderScalePercent(),
		GetTextureLevel(), GetShadowLevel(), GetLightingLevel(), Settings->GetGlobalIlluminationQuality(),
		*CXGfx::GetCVarText(TEXT("r.Streaming.PoolSize")), *CXGfx::GetCVarText(TEXT("r.Streaming.LimitPoolSizeToVRAM")),
		*CXGfx::GetCVarText(TEXT("r.Shadow.Virtual.MaxPhysicalPages")), *CXGfx::GetCVarText(TEXT("r.ScreenPercentage")));
}

// =============================================================================================
// 콘솔 명령

namespace CXGfx
{
	UCXGraphicsSubsystem* FromWorld(UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UCXGraphicsSubsystem>() : nullptr;
	}

	static FAutoConsoleCommandWithWorldArgsAndOutputDevice CmdState(TEXT("CXGfxState"),
		TEXT("그래픽 상태(어댑터·VRAM·프리셋·해상도·CVar)를 출력한다."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda([](const TArray<FString>&, UWorld* World, FOutputDevice& Ar)
		{
			if (UCXGraphicsSubsystem* S = FromWorld(World)) { Ar.Log(*S->DescribeState()); }
		}));

	static FAutoConsoleCommandWithWorldArgsAndOutputDevice CmdPreset(TEXT("CXGfxPreset"),
		TEXT("CXGfxPreset performance|balanced|quality — 프리셋 적용(저장은 안 함, 설정창을 닫으면 저장)."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
		{
			UCXGraphicsSubsystem* S = FromWorld(World);
			if (!S || Args.IsEmpty()) { Ar.Log(TEXT("사용법: CXGfxPreset performance|balanced|quality")); return; }
			const FString& A = Args[0];
			const ECXGraphicsPreset P = A.StartsWith(TEXT("p"), ESearchCase::IgnoreCase) ? ECXGraphicsPreset::Performance
				: A.StartsWith(TEXT("b"), ESearchCase::IgnoreCase) ? ECXGraphicsPreset::Balanced
				: A.StartsWith(TEXT("q"), ESearchCase::IgnoreCase) ? ECXGraphicsPreset::Quality : ECXGraphicsPreset::Custom;
			if (P == ECXGraphicsPreset::Custom) { Ar.Log(TEXT("사용법: CXGfxPreset performance|balanced|quality")); return; }
			S->ApplyPreset(P);
			Ar.Log(*S->DescribeState());
		}));

	static FAutoConsoleCommandWithWorldArgsAndOutputDevice CmdFakeVram(TEXT("CXGfxFakeVram"),
		TEXT("CXGfxFakeVram <GB> — 감지 VRAM을 속인다(자동 설정 구간 시험). 음수/없음이면 해제."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
		{
			UCXGraphicsSubsystem* S = FromWorld(World);
			if (!S) { return; }
			S->SetFakeVramMB(Args.IsEmpty() ? -1 : FMath::RoundToInt(FCString::Atof(*Args[0]) * 1024.0f));
			Ar.Log(*S->DescribeState());
		}));

	static FAutoConsoleCommandWithWorldArgsAndOutputDevice CmdAutoDetect(TEXT("CXGfxAutoDetect"),
		TEXT("자동 설정을 강제로 다시 실행한다(해상도·창 모드 포함, 저장됨)."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda([](const TArray<FString>&, UWorld* World, FOutputDevice& Ar)
		{
			if (UCXGraphicsSubsystem* S = FromWorld(World))
			{
				S->RunAutoDetect();
				Ar.Log(*S->DescribeState());
			}
		}));
}
