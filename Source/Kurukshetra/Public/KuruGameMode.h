// Unreal staging on the shared story core.
// Positions and angles are kept in the browser build's units (metres, x/z ground plane, yaw about up)
// and converted at the edge, so scene scripts port across line for line.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KuruStory.h"
#include "KuruTask.h"
#include "KuruGameMode.generated.h"

class SKuruOverlay;
class ACameraActor;
class UAudioComponent;
class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;

UCLASS()
class AKuruFigure : public AActor
{
	GENERATED_BODY()
public:
	AKuruFigure();
	// Attaches every mesh imported under /Game/Kuru/<Asset>.
	void Build(const FString& Asset);
	void Place(float X, float Z, float Yaw) { Pos = FVector2D(X, Z); YawRad = Yaw; Apply(); }
	void Face(float X, float Z) { YawRad = FMath::Atan2(X - Pos.X, Z - Pos.Y); Apply(); }
	void Apply();
	FVector Head() const;
	FVector Eye() const; float EyeZ = 0.f; float RestHead = 0.f;   // eye level measured from the model, for close shots
	virtual void Tick(float Dt) override;
	// Bone offsets in degrees about the figure's own right/up/forward axes, as in the browser build's Rig.
	void Pose(const TMap<FName, FVector>& Offsets);
	void RefreshPose(float Dt = 0.f);
	void BeginClip(const TCHAR* Name);
	void SampleClip(float Seconds);
	void EndClip();
	UPROPERTY() TObjectPtr<class UAnimSequence> Clip;
	void AnimateFace(float Dt);
	void BeginSpeech(const FString& Line);
	void EndSpeech();
	FName Portrait;
	FString MouthTrack;
	const struct FKuruExpression* Expression = nullptr;
	FVector3f ExpressionPose = FVector3f::ZeroVector;
	float VoiceProgress = -1.f, Round = 0.f, Press = 0.f, Spread = 0.f, Brow = 0.f;
	int32 TimedSamples = 0;
	float PeakRound = 0.f, PeakPress = 0.f, PeakExpression = 0.f;
	TWeakObjectPtr<UStaticMeshComponent> LowerTeeth, Tongue;
	FTransform OralBind;
	FVector JawHinge = FVector::ZeroVector;
	float BlinkIn = 0.f, VoiceLevel = 0.f, Jaw = 0.f, PeakJaw = 0.f;
	void StartGesture(const FString& Line);
	void EndGesture() { Gesture = nullptr; }
	void ApplyGesture(TMap<FName, FVector>& Bones) const;
	void HoldBell();
	void PoseGrip();
	void ReachShoulders(const AKuruFigure& Partner);
	TWeakObjectPtr<AKuruFigure> ShoulderPartner;
	float Reach = 0.f;
	void UpdateBell();
	void PutAwayBell();
	UStaticMeshComponent* WrapLeftHand(bool bThread);
	TWeakObjectPtr<UStaticMeshComponent> Bell, LeftThread, RightThread, LeftRein;
	const struct FKuruGesture* Gesture = nullptr;
	float GestureStart = 0.f;
	// A named pose from the shared table (KuruPoses.h), laid over the relaxed stand and blended in.
	void SetPose(FName Name) { const bool bWas = PoseName == FName("lie"); PoseName = Name; if (bWas != (Name == FName("lie"))) Apply(); }
	// A plain pole in the right hand (staff, spear shaft); metres.
	void Give(float Length, float Radius, FLinearColor Colour, float At = -1.f);
	void Drop();
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Given;
	void Dress(const TCHAR* Slot, uint32 Hex, float Glow = 0.f);
	// A horse: the trot and gallop of the browser build's Horse (Web/src/actors.js), on the horse rig's bones.
	bool bHorse = false; float Phase = 0.f, Off = 0.f;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Wheels;
	double WheelTravel = 0.;
	// elephants: rearing, the swing of the head and tusks, and going down
	bool bElephant = false; float Rear = 0.f, RearK = 0.f, Swing = 0.f, SwingK = 0.f, FallK = 0.f, Side = 1.f; bool bFall = false;
	UPROPERTY() TObjectPtr<AKuruFigure> Rider;
	void ElephantTick(float Dt);
	void HorseTick(float Dt);
	FName PoseName = "stand";
	TMap<FName, FVector> Cur;
	float Dy = 0.f, Roll = 0.f;
	void ShowSlot(const TCHAR* Slot, bool bShow);
	TOptional<FVector2D> WalkTo; float WalkSpeed = 1.4f;
	UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Body;
	float Speed = 0.f, Stride = 0.f, Sway = 0.f;
	FVector HeadOffset = FVector::ZeroVector;
	FVector2D Pos = FVector2D::ZeroVector;
	float YawRad = 0.f, Height = 1.7f, MeshYaw = -90.f;
	int32 NumMeshes = 0;
};

UCLASS()
class AKuruGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AKuruGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	// scene script
	FKuruTask Run();
	FKuruTask Knot();
	void IlaDetail(AKuruFigure* Ila, UStaticMeshComponent* Prop);
	FKuruTask VasuCall();
	FKuruTask Yard();
	FKuruTask Board();
	FKuruTask Alongside();
	FKuruTask Between();
	FKuruTask Memory();
	FKuruTask Crisis();
	FKuruTask Question();
	FKuruTask Teaching();
	FKuruTask Vastness();
	FKuruTask Conches();
	FKuruTask BrokenLine();
	FKuruTask Grove();
	FKuruTask Channel();
	FKuruTask Reconnect();
	FKuruTask Roll();
	void Dusk(float K);
	FKuruTask D06Open();
	FKuruTask D06Turn();
	FKuruTask D06Close();
	void D06Stage();
	AKuruFigure* D06Commander(float X, float Z);
	FKuruTask D08Open();
	FKuruTask D08Turn();
	FKuruTask D08Close();
	AKuruFigure* D08Iravan(float X, float Z);
	AActor* Reeds(float Cx, float Cz, float R, int32 N, int32 Seed);
	FKuruTask D10Open();
	FKuruTask D10Turn();
	FKuruTask D10Close();
	AActor* D10Arrow(FVector At, FVector Dir, float Len);
	void D10Stick(AKuruFigure* Bh, int32 N);
	void D10Bedded(AKuruFigure* Bh);
	AKuruFigure* D10Shikhandi(float X, float Z);
	TArray<TWeakObjectPtr<AActor>> D10Stuck; FRandomStream D10Rand; bool bD10Bow = false;
	FKuruTask D11Open();
	FKuruTask D11Turn();
	FKuruTask D11Close();
	FKuruTask D11DronaTo(float Z1, float Sec);
	void D11Ring(float Cx, float Cz, int32 N);
	void D11Spread();
	float D11Keep(float Cx, float Cz, bool bMoving);
	void D11Fall(AKuruFigure* H, FVector From);
	AKuruFigure* D11KingCar();
	void D11Drona(float Z);
	TArray<AKuruFigure*> D11Men; TArray<float> D11Slot; float D11Z = 0.f;
	FKuruTask D12Open();
	FKuruTask D12Turn();
	FKuruTask D12Close();
	FKuruTask D12Loose();
	void D12Horn(float Vol, const TCHAR* Obj, const TCHAR* Key);
	AKuruFigure* CastAs(const TCHAR* Role, const FString& Id, float X, float Z, float Yaw);
	FKuruTask D13Open();
	FKuruTask D13Turn();
	FKuruTask D13Close();
	struct FD13Ring { float R = 0, W = 0, Gw = 0, A = 0, To = -1; bool bShut = false; TArray<AKuruFigure*> Men; };
	TArray<FD13Ring> D13Rings;
	void D13Wheel(const TArray<FVector4>& Defs, const TArray<float>& A0);
	void D13Turn_(float Dt);
	FVector2D D13Gap(int32 K, float Off) const;
	bool D13Blocked(FVector2D From, FVector2D To) const;
	AActor* Hoop(FVector At, FVector Normal, float Rad, float Thick, FLinearColor Col, float ArcDeg = 360.f, int32 Spokes = 0);
	AActor* D13Disc(FVector At, FVector Normal, float Rad, FLinearColor Col = FLinearColor(0.1f, 0.05f, 0.02f));
	FKuruTask D14Open();
	FKuruTask D14Turn();
	FKuruTask D14Close();
	FKuruTask D14Loose(TArray<AKuruFigure*> Men, int32 N);
	void D14Sun(int32 N, const TCHAR* Obj);
	AKuruFigure* D14Car(const FString& Id, float X, float Z, float Yaw, const TCHAR* Role);
	void D14Host(const TArray<float>& Zs, FVector2D Face, const TCHAR* Tag);
	TArray<AKuruFigure*> D14Line(const TCHAR* Tag, float X, float Z, int32 N, FVector2D Face);
	void D14Light(float Sun, float Sky, FLinearColor Col);
	void SetNight(float K);
	UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> FogC;
	UPROPERTY() TObjectPtr<class UDirectionalLightComponent> FillC;
	FKuruTask D15Open();
	FKuruTask D15Turn();
	FKuruTask D15Close();
	void D15Stage(float Dusk_, float Lift, bool bDrona, bool bFlanks);
	void D15Blow(bool bOn);
	FKuruTask D18Open();
	FKuruTask D18Turn();
	FKuruTask D18Close();
	UMaterialInstanceDynamic* D18Lake();
	void D18Setup(float DuskK);
	FKuruTask A01Open();
	FKuruTask A01Turn();
	FKuruTask A01Close();
	void A1Burnt(float X, float Z, float S, bool bLit);
	void A1Setup(float DuskK, bool bCamp);
	FKuruTask A02Open();
	FKuruTask A02Turn();
	FKuruTask A02Close();
	float A2Hall();
	TArray<TWeakObjectPtr<AActor>> TentCloth;
	TArray<TWeakObjectPtr<AActor>> BakedStandards;
	void ApplySettings(bool bWrite);
	FString Lang = TEXT("en"); float UiScale = 1.f;
	int32 PauseIndex = 0, KeepSlot = 0; FString KeptNote; void ShowPause(); TArray<int32> MenuPicks; bool bPauseTested = false; double PauseUntil = 0.0;
	float MoveDy = -1e9f;   // height of a built floor the player walks on, when set
	float ExteriorExposure = 2.4f;
	bool bLooking = false;
	FVector GazeTarget = FVector::ZeroVector;
	float GazeProgress = 0.f;
	float LastLook = -2.f;
	bool bRoadView = false;
	UInstancedStaticMeshComponent* Scenery(const TCHAR* Name, const TCHAR* Folder = TEXT("Hall"));
	void FieldCompanies(bool bSearch);
	UInstancedStaticMeshComponent* RankGroup(const TCHAR* Mesh, FLinearColor Cloth);
	void ApproachRanks();
	void PlaceScenery(UInstancedStaticMeshComponent* Mesh, FVector At, float Yaw = 0.f, FVector Scale = FVector::OneVector);
	FKuruTask D17Open();
	FKuruTask D17Turn();
	FKuruTask D17Close();
	TArray<AKuruFigure*> D17Ranks(float ZK, float ZP, int32 N, float Gap);
	void D17Field(float Kx, float Kz);
	FKuruTask D16Open();
	FKuruTask D16Turn();
	FKuruTask D16Close();
	AKuruFigure* D16Car(const FString& Id, float X, float Z, float Yaw);
	void D16Seat(AKuruFigure* H, AKuruFigure* C, bool bDriver);
	void D16Camp(float X0, float Z0, float Z1, const TCHAR* Role, bool bLit);
	AKuruFigure* D16Karna(float X, float Z);
	FKuruTask D14NOpen();
	FKuruTask D14NTurn();
	FKuruTask D14NClose();
	FKuruTask DNBar(float Vol);
	AActor* DNLight(FVector At, float Lumens, FLinearColor C, float Radius);
	void DNStage(float Night, const TArray<FVector>& Torches, bool bLit);
	AKuruFigure* DNVasuDrum();
	AKuruFigure* DNBody();
	AKuruFigure* D13Abhi(float X, float Z);
	FKuruTask D09Open();
	FKuruTask D09Turn();
	FKuruTask D09Close();
	FKuruTask D09Abreast(float ToZ, float Dir, const TCHAR* HaltLine);
	AKuruFigure* D09Field();
	AKuruFigure* D09Night(bool bBack);
	TArray<AKuruFigure*> D9Line; TArray<float> D9Off; TWeakObjectPtr<AActor> D9Moon, Ranks; bool bD9Whip = false;
	FKuruTask D07Open();
	FKuruTask D07Turn();
	FKuruTask D07Close();
	void D07Stage();
	void D07ButtProps();
	TArray<int32> ExGrades; FName RivalRest = "spear"; bool bD7Butt = false;
	FKuruTask D05Open();
	FKuruTask D05Calls();
	FKuruTask D05Bench();
	void D05Stage();
	void D05BenchProps(bool bBowls);
	AKuruFigure* D05Satyaki(float X, float Z, bool bSpear);
	void ClearDayProps();
	TArray<TWeakObjectPtr<AActor>> DayProps; bool bStaged = false, bD5Bench = false, bD5Bowls = false;
	FKuruTask D04Open();
	FKuruTask D04Rise();
	FKuruTask D04Sky();
	FKuruTask D04Farewell();
	FKuruTask D04Close();
	void D04Stage();
	AKuruFigure* D04Bhima(float X, float Z, bool bPlace);
	AKuruFigure* D04Ghat(float X, float Z, float K);
	bool bMace = false, bD4Props = false, bD4Pot = false; float FovWarp = 0.f, MoveScale = 1.f;
	TFunction<void(float)> OnTick;
	FKuruTask D03Open();
	FKuruTask D03Palm();
	FKuruTask D03Down();
	FKuruTask D03Return();
	FKuruTask D03Close();
	void D03Stage();
	FKuruTask IlaTalk(float FromX, float FromZ);
	bool bKrAfoot = false; float CamDist = 0.f;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Discus;
	FKuruTask D02Open();
	FKuruTask D02Wind();
	FKuruTask D02Kalinga();
	FKuruTask D02Turn();
	FKuruTask D02Close();
	FKuruTask BhimaWork(AKuruFigure* Bh);
	FKuruTask Recognise(TArray<FVector> Targets, FString ReadPrompt, FString CallPrompt, bool bElders = false, TArray<FString> Names = {});
	AKuruFigure* Elephant(const FString& Id, float X, float Z, float Yaw, float Scale, const FString& RiderAsset);
	AActor* Standard(float X, float Z, bool bMend, float High, float Wide);
	void Company(const FString& Id, float X, float Z, int32 N);
	void ResetStage();
	void PlaceCar(float X, float Z, float Yaw);
	TSet<int32> RecKnown; int32 RecIndex = -1; bool bRecChosen = false;
	TArray<TPair<AKuruFigure*, bool>> Blows; bool bBlowBusy = false, bBlowStop = false;
	TMap<FString, TObjectPtr<AActor>> Flags;
	void Loose(FVector From, FVector To);
	void Elders();
	void StageTalk(bool bStanding);
	void Shot(FVector Pos, FVector Look, float Fov) { CinePos = Pos; CineLook = Look; CineFov = Fov; bCine = true; }
	FKuruTask DriveTo(TArray<FVector2D> Points, float MaxSpeed);
	void Mount();
	void UpdateCar(float Dt);
	struct FDust
	{
		TWeakObjectPtr<UStaticMeshComponent> Sheet;
		TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
		FVector Origin = FVector::ZeroVector;
		float Age = 1.f, Scale = 1.f, Seed = 0.f;
	};
	TArray<FDust> Trail, FieldHaze;
	FRandomStream DustRandom{8301};
	int32 NextDust = 0;
	float AxleTravel = 0.f;
	void AddDust(FDust& Puff);
	void LiftDust(FVector2D At, float Size);
	void RoadDust(FVector2D Previous, float Speed, float Dt);
	void UpdateDust(float Dt);
	void BuildClouds();
	TWeakObjectPtr<UMaterialInstanceDynamic> CloudLayer;
	// The cue-and-answer exchange, run by the shared core's kuru::Exchange. Cues are "shoulder" (brace) or "step" (step aside).
	FKuruTask Exchange(TArray<FString> Cues, TArray<float> AnticipationMs, AKuruFigure* Rival);
	void Populate();
	FKuruTask Say(FString Key, AKuruFigure* Performer = nullptr);
	FKuruTask Choose(FString Question, TArray<FString> Keys);
	FKuruTask Reach(float X, float Z, FString Prompt, float Radius = 2.2f);
	FKuruTask FadeTo(float Alpha, float Seconds);
	FKuruUntil Wait(float Seconds);
	FKuruUntil Until(TFunction<bool()> Ready) { return FKuruUntil{ &Scheduler, MoveTemp(Ready) }; }

	void BuildWorld();
	void HangBells(float WorldYaw);
	AKuruFigure* Spawn(const FString& Id, const FString& Asset, float X, float Z, float Yaw = PI, float Scale = 1.f);
	void Prop(const TCHAR* Shape, FVector Metres, FVector Scale, FLinearColor Colour, float YawDeg = 0.f);
	void TwoShot(AKuruFigure* A, AKuruFigure* B, float Dist, FVector2D Toward);
	void FrontShot(AKuruFigure* H, float Dist, float Side, float Fov);
	// while set, each spoken line is shot on the face of whoever speaks it
	void Talk(AKuruFigure* A = nullptr, const TCHAR* AName = TEXT(""), AKuruFigure* B = nullptr) { TalkA = A; TalkB = B; TalkAName = AName; }
	TWeakObjectPtr<AKuruFigure> TalkA, TalkB; FString TalkAName;
	void UpdatePlayer(float Dt);
	void UpdateCamera(float Dt);
	bool Pressed(const FKey& Key) const;
	TMap<FName, FKey> Binds; FKey Bound(const FKey& K) const { const FKey* B = Binds.Find(K.GetFName()); return B ? *B : K; }
	void SaveBinds(bool bWrite); void Rebind(int32 Row, const FKey& Got); bool PauseKeysTick();
	TArray<FString> BindingRows(int32 CaptureRow = INDEX_NONE) const;
	FKey PadFor(const FKey& Key) const;
	bool bAgainDone = false;
	// settings for players who cannot rely on sound or are troubled by a shaking view
	bool bCaptions = false, bSteady = false; double CaptionUntil = 0.0; TMap<FString, TPair<FString, double>> Caps;
	FString SoundBearing(const FVector2D& At) const;
	void Sfx(class USoundWave* W, float Vol = 1.f, float Pitch = 1.f, const FVector2D* At = nullptr);
	int32 KeyMode = 0, KeyRow = 0; bool bKeysTested = false;
	bool bPadHints = false, bCapturingKey = false;
	void UpdateInputDevice();
	FString KeyName(const FKey& K) const;
public:
	// Height of the field in metres at browser-build (x, z); the same function as Web/src/world.js ground().
	static float Ground(float X, float Z);
private:
	static FVector ToUE(float X, float Y, float Z) { return FVector(X * 100.f, Z * 100.f, Y * 100.f); }

	FKuruStory Story;
	FKuruScheduler Scheduler;
	TOptional<FKuruTask> Root;
	TSharedPtr<SKuruOverlay> Overlay;

	UPROPERTY() TObjectPtr<ACameraActor> Camera;
	UPROPERTY() TObjectPtr<AKuruFigure> Player;
	TWeakObjectPtr<AKuruFigure> WalkPartner;
	UPROPERTY() TMap<FString, TObjectPtr<AKuruFigure>> Figures;
	float ShakeSeen = 0.f;
	UPROPERTY() TObjectPtr<UAudioComponent> Voice;
	UPROPERTY() TObjectPtr<AActor> Marker;
	UPROPERTY() TObjectPtr<AKuruFigure> Carrying;

	TArray<FVector2D> CarPath; float CarSpeed = 0.f, CarMax = 0.f;
	FName KrPose = "reins"; float KrYawOff = 0.f, RiderDrop = 0.f, SunBase = 11.f, SkyBase = 1.2f;
	UPROPERTY() TObjectPtr<class UDirectionalLightComponent> SunLight;
	UPROPERTY() TObjectPtr<class UDirectionalLightComponent> GroundBounce;
	UPROPERTY() TObjectPtr<class USkyLightComponent> SkyFill;
	bool bRiding = false; float ToastUntil = 0.f; int32 ExClean = 0, ExStaggers = 0;
	bool bControl = false, bCine = false, bAuto = false, bInteract = false;
	FVector CinePos = FVector::ZeroVector, CineLook = FVector::ZeroVector;
	float CineFov = 32.f, CamYaw = PI, CamPitch = 0.12f, Time = 0.f, AutoPress = 0.f, ShotEvery = 0.f, ShotAt = 0.f, Fade = 1.f;
	int32 ShotIndex = 0, ChoiceIndex = 0;
	FString Pick, ShotDir;
	struct FKuruArrow { TWeakObjectPtr<AActor> Actor; FVector From, To; float T; };
	TArray<FKuruArrow> Arrows; float Shake = 0.f;
	TFunction<void(const FString&)> OnWindow;
	TOptional<FVector2D> Nav;
};
