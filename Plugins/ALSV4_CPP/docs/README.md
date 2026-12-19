# ALS-Community (ALSV4_CPP) 核心架构总结与复刻指南

这份 README 旨在帮助开发者解构 ALS 的底层逻辑，以便在 UE 5.7.4 环境下进行复刻学习。

## 1. 项目概览 (Architectural Overview)
ALS-Community 是对原版插件蓝图的高性能 C++ 改写。它采用了 **“数据驱动 + 状态机”** 的设计模式，核心逻辑由 C++ 处理，复杂的动画表现由蓝图（AnimBP）承载。

### 核心文件夹结构：
*   `Public/Library`: 包含所有的枚举 (`Enum`) 和结构体 (`Struct`)。这是 ALS 的 DNA，定义了角色的所有运动状态。
*   `Public/Character`: 逻辑核心，包含 `ALSBaseCharacter` 和 `ALSCharacterMovementComponent`。
*   `Public/Components`: 功能组件化，如 `ALSMantleComponent`（攀爬/翻越）。
*   `Public/Character/Animation`: 动画驱动，包含 `ALSCharacterAnimInstance` 和相机逻辑。

---

## 2. 核心系统解析

### A. 状态管理系统 (State Management)
ALS 的一切运动都由状态决定。
*   **MovementState**: Grounded (地面), InAir (空中), Mantling (翻越), Ragdoll (布娃娃)。
*   **RotationMode**: Velocity Direction (速度方向), Looking Direction (看向方向), Aiming (瞄准)。
*   **Gait**: Walking, Running, Sprinting。
*   **Stance**: Standing, Crouching。

**源码要点**：在 `ALSBaseCharacter::Tick` 中，系统会根据当前的 `MovementState` 调用不同的更新函数（如 `UpdateCharacterMovement` 或 `RagdollUpdate`）。

### B. 运动组件 (Custom Movement Component)
`UALSCharacterMovementComponent` 继承自 `UCharacterMovementComponent`，并做了以下增强：
*   **Gait 控制**：将 UE 原生的 `MaxWalkSpeed` 细化为根据 `Gait` 动态映射。
*   **网络预测**：通过 `FSavedMove_My` 实现了自定义运动参数（如 Gait）的网络同步和预测。
*   **平滑加速**：使用了自定义曲线（Curves）来处理加速度和摩擦力，使角色起步和止步更有肉感。

### C. 动画驱动逻辑 (Animation Instance)
这是 ALS 最精华的部分。`UALSCharacterAnimInstance` 不仅仅是播放动画，它在 `NativeUpdateAnimation` 中实时计算：
*   **Lean (倾斜)**：根据速度变化率计算角色跑动中的倾斜角度。
*   **Pivot (转向)**：监测速度方向的突变，触发转向动画（Pivot）。
*   **Foot IK**: 实时计算脚部与地面的贴合。
*   **Turn In Place**: 原地转动逻辑。

### D. 攀爬翻越系统 (Mantle System)
`ALSMantleComponent` 是一个独立的组件，通过复杂的 **多向射线检测 (Trace)** 来判断障碍物的高度和深度。
1.  **Check**: 检测前方是否有可攀爬边缘。
2.  **Start**: 计算目标位置，并开始播放 Timeline 同步。
3.  **Update**: 利用动画蒙版 (Montage) 和 Root Motion 实现物理与动画的完美对位。

---

## 3. 复刻学习指南 (How to Replicate)

如果你要复刻 ALS，建议按以下顺序进行：

### 第一阶段：基础架构 (The Skeleton)
1.  **拷贝枚举与结构体**：先在自己的项目中创建 `ALSCharacterEnumLibrary` 和 `ALSCharacterStructLibrary`。这是后续所有逻辑的基础。
2.  **创建 Base Character**：新建 C++ 类继承自 `ACharacter`，并在构造函数中替换为自定义的 `MovementComponent`。

### 第二阶段：基本位移与状态转换
1.  **实现 Essential Values**：在 `Tick` 中计算 `Speed`, `Acceleration`, `Direction`。
2.  **对接 Enhanced Input**：将输入映射到 `DesiredGait` 和 `DesiredRotationMode` 变量。
3.  **重写速度映射**：在 `MovementComponent` 中，根据当前 Gait 修改 `MaxWalkSpeed`。

### 第三阶段：动画实例重构 (灵魂工程)
1.  **数据拉取**：在 `NativeUpdateAnimation` 中从 Character 类实时获取运动数据。
2.  **实现 Lean 和转向逻辑**：这是 ALS 看起来“丝滑”的关键。
3.  **AnimBP 状态机**：参考 `ALS_AnimBP`，手动连接状态机。注意 ALS 大量使用了 **Linked Anim Graphs** 和 **Animation Layers** 来解耦不同武器/覆盖状态。

### 第四阶段：物理与特殊效果
1.  **Ragdoll 系统**：学习它是如何在物理模拟和动画姿态之间平滑切换的（重点：`Snapshot` 姿态捕捉）。
2.  **Mantle 系统**：这部分逻辑最难，建议先理清射线检测的逻辑，再写代码。

---

## 4. 在 UE 5.7.4 中的特殊注意事项
*   **Enhanced Input**: ALS-Community 已经切换到增强输入系统，复刻时请直接使用 `UInputMappingContext`。
*   **Motion Warping**: 建议在复刻翻越系统时，配合 UE5 原生的 `Motion Warping` 插件，可以大大简化原来 ALS 需要手动计算位移的逻辑。
*   **IK Rig**: 相比 ALS 的手动 Foot IK，UE5 推荐使用 `IK Rig` 和 `CR_Mannequin_BasicFootIK`。

---

**建议操作**：
*   先打开 Xcode 中的 `ALSBaseCharacter.cpp`。
*   搜索 `SetEssentialValues` 函数。
*   这是每一帧数据的源头，从这里开始你的代码研读之旅。
