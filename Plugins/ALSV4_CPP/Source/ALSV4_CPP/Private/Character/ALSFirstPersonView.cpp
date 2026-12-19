#include "Character/ALSFirstPersonView.h"
#include "Character/ALSCharacter.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace ALSView
{
// 运行时可用 als.FP.Enabled 0/1 对照原版。三个偏移是相机空间厘米值，
// 在 Update 中限幅后叠加到普通持枪和瞄准目标，调试时要检查两种姿势。
static TAutoConsoleVariable<int32> Enabled(TEXT("als.FP.Enabled"), 1,
	TEXT("Local M4A1/M9 viewmodel. 0 restores the original ALS camera."));
static TAutoConsoleVariable<float> Forward(TEXT("als.FP.Forward"), 0.f, TEXT("Grip offset in cm."));
static TAutoConsoleVariable<float> Right(TEXT("als.FP.Right"), 0.f, TEXT("Grip offset in cm."));
static TAutoConsoleVariable<float> Up(TEXT("als.FP.Up"), 0.f, TEXT("Grip offset in cm."));

// 进入第一人称才创建显示组件，不生成新的 .uasset。原 Mesh 仍承担 ALS 动画和玩法逻辑。
// 使用 PoseableMesh 可以直接写骨骼，不需要给显示副本再挂一个 AnimBP。
static UPoseableMeshComponent* CreatePart(AALSCharacter& Owner, USkeletalMeshComponent& Source)
{
	auto* Part = NewObject<UPoseableMeshComponent>(&Owner, NAME_None, RF_Transient);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// 显示副本不参与阻挡、Overlap 和导航。OnlyOwnerSee 作用于显示，不能代替网络权限检查。
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	Part->SetOnlyOwnerSee(true);
	// 避免投出两套角色阴影。FirstPerson 标记配合 Update 里 POV 上的独立投影参数使用。
	Part->SetCastShadow(false);
	Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	Part->SetSkinnedAssetAndUpdate(Source.GetSkeletalMeshAsset());
	Part->RegisterComponent();
	// 禁用组件自己的 Tick，下面写完姿势后显式调用 RefreshBoneTransforms 提交结果。
	Part->SetComponentTickEnabled(false);
	return Part;
}

// 换枪、换肤时跟随源资源和材质。即便跳过骨骼复制，材质仍需同步。
// 步枪在初始化后保留独立指姿，手枪仍读取 ALS 动画，武器本身每次更新都复制姿势。
static void CopyPose(UPoseableMeshComponent& Part, USkeletalMeshComponent& Source, bool bCopyBones = true)
{
	if (Part.GetSkinnedAsset() != Source.GetSkinnedAsset())
	{
		Part.SetSkinnedAssetAndUpdate(Source.GetSkeletalMeshAsset());
		Part.EmptyOverrideMaterials();
	}
	for (int32 I = 0; I < Source.GetNumMaterials(); ++I)
	{
		if (Part.GetMaterial(I) != Source.GetMaterial(I))
		{
			Part.SetMaterial(I, Source.GetMaterial(I));
		}
	}
	if (bCopyBones) Part.CopyPoseFromSkeletalComponent(&Source);
}

// M4A1 标定数据。取水平瞄准时的枪械组件为原点，记录大臂、小臂和手腕。
// 四元数顺序为 X、Y、Z、W，位置单位为厘米。换骨架、枪轴或握把后应重新标定。
// 以下常量仅描述一个姿势，举枪、转向和运动由后面的目标变换和 IK 产生。
// Snapshot of the project's ALS mannequin holding M4A1 at level aim.
// Segment frames and wrists are gun-relative. Finger rotations are parent-local
// from the relaxed grip after aim release. Apply once per viewmodel / overlay.
struct FRifleArm
{
	FTransform Upper, Lower, Hand;
};

static const FRifleArm RifleLeft = {
	FTransform(FQuat(0.0070602, 0.5745268, 0.5123808, 0.6382281).GetNormalized(), FVector(30.133, -26.925, 6.889)),
	FTransform(FQuat(0.3830518, 0.4193573, 0.8146427, 0.1173374).GetNormalized(), FVector(24.513, -6.835, -15.141)),
	FTransform(FQuat(-0.6475723, -0.7323527, -0.1017182, 0.1842909).GetNormalized(), FVector(6.197, 6.988, -0.961)),
};
static const FRifleArm RifleRight = {
	FTransform(FQuat(-0.7994924, 0.1998757, -0.5661078, 0.0195868).GetNormalized(), FVector(-5.406, -37.03, 8.076)),
	FTransform(FQuat(-0.2031358, 0.7986703, -0.2511977, 0.507702).GetNormalized(), FVector(-13.875, -26.661, -19.15)),
	FTransform(FQuat(0.0203558, 0.0293893, -0.6299326, 0.7758266).GetNormalized(), FVector(-3.032, -11.028, -0.027)),
};

// 手指用松开瞄准后的局部旋转。原型只保存关节朝向，从当前模型参考姿势读取指节长度。
// 必须按指根到指尖的顺序应用，否则孩子会使用旧的父骨骼变换。
static void ApplyRifleFingers(UPoseableMeshComponent& Arms)
{
	struct FFinger { FName Bone; FQuat Rotation; };
	static const FFinger Pose[] = {
		{TEXT("index_01_l"), FQuat(-0.0189215, -0.1675161, -0.3633839, 0.9162601)},
		{TEXT("index_02_l"), FQuat(-0.0081484, -0.0093081, -0.6599322, 0.7512233)},
		{TEXT("index_03_l"), FQuat(-0.0131535, 0.0009766, -0.4604327, 0.8875966)},
		{TEXT("middle_01_l"), FQuat(0.0860317, -0.095645, -0.6147039, 0.7781965)},
		{TEXT("middle_02_l"), FQuat(0.0128178, 0.015656, -0.5540941, 0.8322081)},
		{TEXT("middle_03_l"), FQuat(0.0191656, -0.033845, -0.4101688, 0.9111799)},
		{TEXT("pinky_01_l"), FQuat(0.2161321, -0.0732139, -0.6910611, 0.6858288)},
		{TEXT("pinky_02_l"), FQuat(-0.0036927, -0.0142827, -0.582934, 0.8123856)},
		{TEXT("pinky_03_l"), FQuat(-0.0067446, 0.0332957, -0.1029695, 0.9941042)},
		{TEXT("ring_01_l"), FQuat(0.1736808, -0.0852077, -0.6737266, 0.713209)},
		{TEXT("ring_02_l"), FQuat(0.0027161, -0.0145268, -0.5621509, 0.8269026)},
		{TEXT("ring_03_l"), FQuat(-0.0071413, 0.0252388, -0.1707816, 0.9849597)},
		{TEXT("thumb_01_l"), FQuat(-0.6039613, 0.2354503, 0.196112, 0.7357541)},
		{TEXT("thumb_02_l"), FQuat(-0.0025941, 0.0867946, -0.1301309, 0.9876871)},
		{TEXT("thumb_03_l"), FQuat(-0.0213935, 0.0018616, 0.1079135, 0.9939283)},
		{TEXT("index_01_r"), FQuat(-0.0709447, -0.0245825, -0.1804774, 0.9807092)},
		{TEXT("index_02_r"), FQuat(-0.0122373, -0.0018051, -0.0156261, 0.9998014)},
		{TEXT("index_03_r"), FQuat(-0.0105947, 0.0078368, 0.0822157, 0.9965274)},
		{TEXT("middle_01_r"), FQuat(-0.0037233, -0.063509, -0.5685904, 0.8201571)},
		{TEXT("middle_02_r"), FQuat(0.0086978, 0.0182806, -0.7369304, 0.6756654)},
		{TEXT("middle_03_r"), FQuat(0.0138554, -0.0363475, -0.2683187, 0.9625445)},
		{TEXT("pinky_01_r"), FQuat(0.1941588, -0.1198767, -0.5193945, 0.8235055)},
		{TEXT("pinky_02_r"), FQuat(-0.0005799, -0.0147404, -0.7415082, 0.6707816)},
		{TEXT("pinky_03_r"), FQuat(-0.0168462, 0.0294809, -0.4102298, 0.9113499)},
		{TEXT("ring_01_r"), FQuat(0.0913114, -0.0655843, -0.5560778, 0.8234916)},
		{TEXT("ring_02_r"), FQuat(0.0061037, -0.0134587, -0.7423017, 0.6699028)},
		{TEXT("ring_03_r"), FQuat(-0.0100101, 0.0242622, -0.2824793, 0.9589143)},
		{TEXT("thumb_01_r"), FQuat(-0.7787714, 0.4021119, -0.0606708, 0.4776403)},
		{TEXT("thumb_02_r"), FQuat(-0.0152593, 0.0854823, -0.2730796, 0.9580644)},
		{TEXT("thumb_03_r"), FQuat(-0.0205084, -0.0062868, -0.2742393, 0.9614222)},
	};
	// Parents precede children in the table, so keep the mesh's own phalanx lengths.
	const FReferenceSkeleton& Ref = Arms.GetSkinnedAsset()->GetRefSkeleton();
	for (const FFinger& Finger : Pose)
	{
		// 不同骨架可能缺少指节。跳过缺失项只能避免错误，并不等于完成重定向。
		const int32 Index = Ref.FindBoneIndex(Finger.Bone);
		if (Index == INDEX_NONE) continue;
		FTransform Local = Ref.GetRefBonePose()[Index];
		FQuat Rotation = Finger.Rotation.GetNormalized();
		if (Finger.Bone == TEXT("thumb_01_l"))
		{
			// Lay the thumb along the handguard instead of over the sight.
			// 这项修正定义在枪空间。用手腕旋转做坐标变换，再叠加到拇指第一节的局部旋转。
			const FQuat Wrist = RifleLeft.Hand.GetRotation();
			const FQuat Fold(FVector::ForwardVector, FMath::DegreesToRadians(-36.0));
			Rotation = Wrist.Inverse() * Fold * Wrist * Rotation;
		}
		Local.SetRotation(Rotation.GetNormalized());
		// SetBoneTransformByName 接收组件空间。UE 的变换相乘按“局部 × 父级”得到组件变换。
		const FTransform Parent = Arms.GetBoneTransformByName(Arms.GetParentBone(Finger.Bone), EBoneSpaces::ComponentSpace);
		Arms.SetBoneTransformByName(Finger.Bone, Local * Parent, EBoneSpaces::ComponentSpace);
	}
}

// 手写双骨骼 IK。先算出枪在相机中的位置，再把枪上的握点变成腕目标，最后求肘。
// Arms 组件的世界变换等于相机变换，因此以下目标位置可直接当作 Arms 组件空间使用。
static void SolveArm(UPoseableMeshComponent& Arms, USkeletalMeshComponent& Source,
	const FTransform& GunInBody, const FTransform& Target, bool bRight, bool bRifle)
{
	const FName Upper = bRight ? TEXT("upperarm_r") : TEXT("upperarm_l");
	const FName Lower = bRight ? TEXT("lowerarm_r") : TEXT("lowerarm_l");
	const FName Hand = bRight ? TEXT("hand_r") : TEXT("hand_l");
	// 步枪采用标定帧，防止第三人称从低持枪切到瞄准时改变第一人称腕角。
	// 手枪读取身体组件空间的当前动画。两条分支各自在同一空间内算臂长。
	const FRifleArm& Rifle = bRight ? RifleRight : RifleLeft;
	const FTransform A = bRifle ? Rifle.Upper : Source.GetSocketTransform(Upper, RTS_Component);
	const FTransform B = bRifle ? Rifle.Lower : Source.GetSocketTransform(Lower, RTS_Component);
	const FTransform H = bRifle ? Rifle.Hand : Source.GetSocketTransform(Hand, RTS_Component);
	const FVector AB = B.GetLocation() - A.GetLocation();
	const FVector BH = H.GetLocation() - B.GetLocation();
	FTransform LocalHand = H;
	if (!bRifle)
	{
		// M9 先把当前手腕转为枪局部坐标，再把位置限制在预设握点半径 2.5 cm 内。
		// 这里保留了动画里的旋转，单手和双手的视觉效果仍依赖 ALS 原动作。
		const FVector Grip = bRight ? FVector(-1.5,-9.5,-2) : FVector(4.5,-8,-5);
		LocalHand = H.GetRelativeTransform(GunInBody);
		LocalHand.SetLocation(Grip + (LocalHand.GetLocation() - Grip).GetClampedToMaxSize(2.5));
	}
	else if (!bRight)
	{
		// Move the supporting hand from the magazine well onto the handguard.
		// 本项目枪口沿局部 +Y。支撑手向枪口移动 10 cm 并抬高 3.5 cm，避开弹匣。
		LocalHand.AddToTranslation(FVector(0, 10, 3.5));
	}
	// LocalHand 表示手相对枪，Target 表示枪相对相机。相乘得到手相对相机的目标。
	const FTransform Wrist = LocalHand * Target;
	const double Side = bRight ? 1. : -1.;
	// 肩点是视效参数，与真实角色锁骨分离。Side 让左右手肘朝相反方向略微外展。
	const FVector Shoulder(bRifle ? -1. : -6., Side * 18., -20.);
	const FVector Reach = Wrist.GetLocation() - Shoulder;
	// D 为肩到腕的距离，最小值仅用于防止除零。把肘部偏向投影到垂直于肩腕轴的平面。
	const double D = FMath::Max(Reach.Size(), 0.01);
	const FVector Axis = Reach / D;
	const FVector Pole(0., Side * 0.65, -1.);
	const FVector Bend = FVector::VectorPlaneProject(Pole, Axis).GetSafeNormal();
	// 余弦定理给出肘在肩腕轴上的投影 Along，勾股定理给出垂直距离 Height。
	// 负数钳到零只防止开方出错。目标超出可达范围或 Pole 共线时可能拉伸或翻肘。
	const double Along = (AB.SizeSquared() - BH.SizeSquared() + D * D) / (2. * D);
	const double Height = FMath::Sqrt(FMath::Max(0., AB.SizeSquared() - Along * Along));
	const FVector Elbow = Shoulder + Axis * Along + Bend * Height;
	auto SetSegment = [&Arms](FName Name, const FTransform& Old, FVector Original, FVector Start, FVector End)
	{
		// 用原骨段方向到目标方向的最短旋转修正骨骼，保留原朝向中的扭转信息。
		const FQuat Turn = FQuat::FindBetweenVectors(Original, End - Start);
		Arms.SetBoneTransformByName(Name, FTransform(Turn * Old.GetRotation(), Start), EBoneSpaces::ComponentSpace);
	};
	// 依次写肩、肘、腕。腕旋转由握枪目标决定，避免瞄准时手掌相对枪身滑动。
	SetSegment(Upper, A, AB, Shoulder, Elbow);
	SetSegment(Lower, B, BH, Elbow, Wrist.GetLocation());
	Arms.SetBoneTransformByName(Hand, Wrist, EBoneSpaces::ComponentSpace);
}
}

// 原型按具体资源名匹配。只换同类枪的资源名也会退出该分支，后续可改由武器配置驱动。
bool FALSFirstPersonView::ShouldUse(const AALSCharacter& C, float Weight)
{
	if (Weight < 0.84f || !ALSView::Enabled.GetValueOnGameThread() || !C.IsPlayerControlled()
		|| !C.SkeletalMesh || !C.SkeletalMesh->GetSkeletalMeshAsset() || !C.GetMesh()->GetSkeletalMeshAsset())
	{
		return false;
	}
	const EALSOverlayState State = C.GetOverlayState();
	const FName Gun = C.SkeletalMesh->GetSkeletalMeshAsset()->GetFName();
	return (State == EALSOverlayState::Rifle && Gun == TEXT("M4A1"))
		|| ((State == EALSOverlayState::PistolOneHanded || State == EALSOverlayState::PistolTwoHanded)
			&& Gun == TEXT("M9"));
}

FALSFirstPersonView::FALSFirstPersonView(AALSCharacter& C)
	: Character(&C), Controller(CastChecked<APlayerController>(C.GetController()))
{
	// 隐藏源网格之后继续刷新姿势，供 FP_Camera、武器挂点和手枪动画读取。
	// 这会增加本地动画开销，因此需要在析构时恢复原值。
	OriginalTick = C.GetMesh()->VisibilityBasedAnimTickOption;
	C.GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Arms = ALSView::CreatePart(C, *C.GetMesh());
	Weapon = ALSView::CreatePart(C, *C.SkeletalMesh);
	// Hide only in this player's view. Preserve third person, shadows and animation.
	// 只向本地控制器的隐藏列表添加源组件，其他观察者仍使用原角色。
	for (USkeletalMeshComponent* Part : {C.GetMesh(), C.SkeletalMesh.Get()})
	{
		if (!Controller->HiddenPrimitiveComponents.Contains(Part))
		{
			Controller->HiddenPrimitiveComponents.Add(Part);
			Hidden.Add(Part);
		}
	}
}

// 离开第一人称、切换观察目标或结束游戏时由相机管理器释放实例。
// 组件可能随关卡先销毁，所以逐个检查弱引用。
FALSFirstPersonView::~FALSFirstPersonView()
{
	if (Character.IsValid())
	{
		Character->GetMesh()->VisibilityBasedAnimTickOption = OriginalTick;
	}
	if (Controller.IsValid())
	{
		for (const auto& Part : Hidden)
		{
			Controller->HiddenPrimitiveComponents.RemoveSingleSwap(Part);
		}
	}
	if (Arms.IsValid()) Arms->DestroyComponent();
	if (Weapon.IsValid()) Weapon->DestroyComponent();
}

void FALSFirstPersonView::Update(FMinimalViewInfo& View, float Weight, float Dt)
{
	if (!Character.IsValid() || !Arms.IsValid() || !Weapon.IsValid()) return;
	AALSCharacter& C = *Character.Get();
	USkeletalMeshComponent& Body = *C.GetMesh();
	USkeletalMeshComponent& Gun = *C.SkeletalMesh;
	// 普通持枪与瞄准共用同一握姿，只对枪械目标做插值。FInterpTo 的 17 是跟随速度，并非帧数。
	const bool bRifle = C.GetOverlayState() == EALSOverlayState::Rifle;
	const bool bAim = C.GetRotationMode() == EALSRotationMode::Aiming;
	Aim = FMath::FInterpTo(Aim, bAim ? 1.f : 0.f, Dt, 17.f);
	// 水平速度决定起伏强度，450 cm/s 达到上限。相位循环，瞄准时将幅度降至约两成。
	const float Speed = C.GetVelocity().Size2D();
	Motion = FMath::FInterpTo(Motion, FMath::Clamp(Speed / 450.f, 0.f, 1.f), Dt, 9.f);
	Stride = FMath::Fmod(Stride + Dt * (6.f + Motion * 5.f), 2.f * PI);
	// Enter over real time, even if the ALS camera curve reaches 1 in one frame.
	// 用单独的 0.22 秒抬枪进度乘上相机权重曲线，减轻最后几帧突然出现的跳变。
	// 每次累计最多 0.05 秒，低帧率时实际历时可能稍长。退回第三人称时由权重压低枪。
	RaiseTime = FMath::Min(RaiseTime + FMath::Min(Dt, 0.05f), 0.22f);
	const float Lift = FMath::SmoothStep(0.f, 0.22f, RaiseTime) * FMath::SmoothStep(0.84f, 1.f, Weight);
	const float Bob = Motion * (1.f - 0.8f * Aim);

	// Keep the camera and the scaled muzzle on this side of nearby walls.
	// 从胶囊轴线内部向 ALS 混合后的视点扫球，补上原第三人称检测之后的这一段。
	// ZLimit 将起点限制在胶囊中线上，忽略持有者自身。只对阻挡 Camera 通道的物体有效。
	const UCapsuleComponent* Capsule = C.GetCapsuleComponent();
	const double Radius = 22.;
	const double ZLimit = FMath::Max(0., Capsule->GetScaledCapsuleHalfHeight() - Capsule->GetScaledCapsuleRadius());
	FVector Start = Capsule->GetComponentLocation();
	Start.Z += FMath::Clamp(View.Location.Z - Start.Z, -ZLimit, ZLimit);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ALSFirstPersonCamera), false, &C);
	FHitResult Hit;
	if (C.GetWorld()->SweepSingleByChannel(Hit, Start, View.Location, FQuat::Identity,
		ECC_Camera, FCollisionShape::MakeSphere(Radius), Params))
	{
		// Hit.Location 为接触时的球心。起点已经穿入障碍时退到起点，不进行通用脱离穿透求解。
		View.Location = Hit.bStartPenetrating ? Start : Hit.Location;
	}
	// 三个不同作用。78 度控制第一人称物体透视，0.18 将其渲染位置缩向镜头。
	// 近裁剪面 1 cm 作用于当前透视视图。不会修改游戏世界里实际枪械和碰撞体的大小。
	View.bUseFirstPersonParameters = true;
	View.FirstPersonFOV = 78.f;
	View.FirstPersonScale = 0.18f;
	View.PerspectiveNearClipPlane = 1.f;
	const FTransform Camera(View.Rotation, View.Location);
	// ALS weapons point along local +Y. Offsets are relative to the weapon root.
	// Hip 和 Raised 为相机局部空间下的枪根目标，X 前、Y 右、Z 上。
	// 工程配置另加 Forward=5。Raised 是人工校准值，没有自动读取瞄具或计算弹道。
	const FVector Hip = bRifle ? FVector(25, 11, -20) : FVector(39, 10, -16);
	const FVector Raised = bRifle ? FVector(19, 0, -15.5) : FVector(37, 0, -10);
	FVector Origin = FMath::Lerp(Hip, Raised, Aim);
	Origin += FVector(FMath::Clamp(ALSView::Forward.GetValueOnGameThread(), -5.f, 5.f),
		FMath::Clamp(ALSView::Right.GetValueOnGameThread(), -6.f, 6.f) + Bob * FMath::Sin(Stride),
		FMath::Clamp(ALSView::Up.GetValueOnGameThread(), -5.f, 5.f) - Bob * FMath::Cos(Stride * 2.f)
		- (1.f - Lift) * 25.f);
	// 抬枪初期额外下压和侧倾，逐渐归零。补偿 -90 度偏航，将枪局部 +Y 对准镜头前方 +X。
	const float LowReady = 1.f - Lift;
	const FRotator Direction(-2.f * (1.f - Aim) - LowReady * 18.f,
		(bRifle ? -4.f : -6.f) * (1.f - Aim), -LowReady * 6.f);
	const FTransform Target(Direction.Quaternion() * FRotator(0,-90,0).Quaternion(), Origin);
	ALSView::CopyPose(*Weapon, Gun);
	// 枪的世界变换 = 相机内的枪目标 × 相机世界变换。只写显示副本，避免右手与枪互相驱动。
	Weapon->SetWorldTransform(Target * Camera);
	// The shoulder stock belongs to the full-body representation. Retract only
	// the viewmodel stock so it cannot cross the near plane when aiming.
	// M4A1 的 stock 骨骼只在显示副本中缩小。换枪时先复制源姿势，避免残留缩放。
	if (bRifle && Weapon->GetBoneIndex(TEXT("stock")) != INDEX_NONE)
	{
		Weapon->SetBoneScaleByName(TEXT("stock"), FVector(0.001), EBoneSpaces::ComponentSpace);
	}
	Weapon->RefreshBoneTransforms();

	// 步枪仅在首次进入、从手枪切回或身体资源改变时重新复制。若每帧都复制，
	// 第三人称动画会覆盖已标定的手指，重现“刚切入和瞄准后握法不同”的问题。
	const bool bInitGrip = bRifle && (!bRifleGrip || Arms->GetSkinnedAsset() != Body.GetSkinnedAsset());
	ALSView::CopyPose(*Arms, Body, !bRifle || bInitGrip);
	bRifleGrip = bRifle;
	Arms->SetWorldTransform(Camera);
	// Park the unused body behind the camera, including the free arm on the M9.
	// Only the solved arm chains come forward into the view frustum.
	// 临时做法：把整身副本的根移到镜头后下方，再单独解出要显示的手臂。
	// 没有删除顶点，肩部蒙皮仍可能拉伸。独立手臂网格可以替换这里的处理。
	Arms->SetBoneTransformByName(TEXT("root"), FTransform(FVector(-155,0,-165)), EBoneSpaces::ComponentSpace);
	const FTransform GunInBody = Gun.GetComponentTransform().GetRelativeTransform(Body.GetComponentTransform());
	ALSView::SolveArm(*Arms, Body, GunInBody, Target, true, bRifle);
	// 单手 M9 不把左臂拉到前方。手指只在步枪初始化帧设置，以后由腕骨带动。
	if (C.GetOverlayState() != EALSOverlayState::PistolOneHanded)
	{
		ALSView::SolveArm(*Arms, Body, GunInBody, Target, false, bRifle);
	}
	if (bInitGrip) ALSView::ApplyRifleFingers(*Arms);
	Arms->RefreshBoneTransforms();
}
