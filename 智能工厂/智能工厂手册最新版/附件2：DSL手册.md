# DSL手册

<style>
/* 控制 TOC 中标题层级 */
.md-toc-h5, .md-toc-h6 {
  display: none;
}
</style>

[TOC]

# 第一章：DSL 简介

实验DSL 语言用于描述 **多组件（多智能体）协同控制系统** 的行为逻辑；支持通过编译器自动转换生成 C 代码来实现所设计的系统。

在该语言中，系统行为逻辑主要从以下四个核心方面被考虑：**功能**、**任务**、**监控**、**容错**，对应 DSL 语言中的语法构件及其职责如下：

|   语言部分   | 关键词                                                | 职责                                                         |
| :----------: | :---------------------------------------------------- | ------------------------------------------------------------ |
|   系统定义   | `system`                                              | 定义系统中的智能体（Agent） —— **功能**<br />定义系统级同步变量 —— 通信<br />定义系统入口场景 —— **任务**<br />声明系统使用的监控器 —— **监控/容错** |
|   功能定义   | `agentType`                                           | 定义组件（智能体）类型及其控制模式（默认/容错模式）和内部变量 |
|   场景逻辑   | `atomicScene`<br />`serialScene`<br />`parallelScene` | 描述场景逻辑，支持串行与并行流程控制，<br />提供 while/if 控制流语句用于条件分支与循环控制 |
| 监控容错逻辑 | `monitor`                                             | 将监控器绑定到指定场景和指定监控点，实现系统运行时的异常检测与容错响应 |

> 说明：此处“场景”并非表示物理环境场景，“场景逻辑”是指系统在特定情形/时期应遵循的结构化行为逻辑。



# 第二章：DSL 语法介绍

## Part 1：系统定义（`system`）

`system` 用于刻画多智能体协同控制系统的整体行为信息，包括：

- 定义系统中包含的所有智能体实例；
- 定义系统变量；
- 定义系统场景，以场景调用`SceneCall` 的形式，指定系统所执行的入口场景；
- 声明系统中使用的监控器。

### 1. 总体结构概览

#### 用户语法（伪代码）

```c
system = {
    agents = { <name>:<type>, ... };
    systemVars = { <type> <name>; ... };
    systemScene = <SceneName>[<agent_list>](<args>);
    monitors = { <monitor_name>, ... };
};
```

<div style="page-break-after: always;"></div>

#### 完整示例

```c
system = {
    agents = {
        belt: ConveyorBelt,
        arm1: CollectArm,
        arm2: CollectArm,
        order: OrderSystem
    };

    systemVars = {
        int collected_cans;	// 已完成收集的物品数量
        int arm_fault;		// 机械臂故障标志
        int factory_state;  // 工厂状态
    };
    
    systemScene = CollectMission[belt, arm1, arm2, order](5.0, 1.0);

    monitors = {
        check_arm_state,
        check_conveyor_wait,
        check_arm_low_battery
    };
};
```

> 🧑‍💻 使用者视角：
> “我在系统中定义了 1 条传送带、2 台收集机械臂和1个订单系统，定义了 3 个系统变量用于跨组件同步，启动 `CollectMission` 这个入口场景，并可使用 3 个监控器保障运行安全。”



### 2. 各组成部分详解

####  `agents` —— 定义系统中的智能体

##### 📌 示例

```c
agents = {
    belt: ConveyorBelt,
    arm1: CollectArm,
    arm2: CollectArm,
    order: OrderSystem
};
```

##### 🧑‍💻 通俗说明

这是你的“演员名单”。你告诉系统：

> “我这个剧本里有哪些角色？每个角色叫什么名字，是什么类型？”
> 比如：一条传送带（ConveyorBelt 类型，名字为 `belt`）、两台收集机械臂（CollectArm 类型，名字为 `arm1`、`arm2`）、一个订单系统（OrderSystem 类型，名字为 `order`）。

##### 📌 关键点

- `agents` 定义系统中的智能体实例，建立“智能体实例名 → 智能体类型”的映射；
- 未在此处定义的智能体实例，后续（如系统场景调用、变量访问时）无法引用；
- 智能体类型（如 `ConveyorBelt`、`CollectArm`）后续必须通过 `agentType` 显式定义。

> Note：底层机制：每个 Agent 一旦被定义，则会有一个**全局唯一 ID**（从 0 开始，按定义顺序分配）。可通过 `this->id` 在 Agent 内部获取自己的 ID；可通过 `this->name` 在 Agent 内部获取自己的名字。



#### `systemVars` —— 定义系统级同步的状态变量

`systemVars` 定义 **用于系统级同步的状态变量**（以下简称为**系统变量**），以辅助多智能体之间的通信协作。在 DSL 的场景逻辑定义中，可以通过 `agentName->systemVar` 这样的语法，**读取任意智能体的系统变量值**，从而实现跨智能体的条件判断与协同决策。

##### 📌 示例

```c
systemVars = {
    int collected_cans;	// 已收集的物品数量
    int arm_fault;		// 机械臂故障标志
    int factory_state;  // 工厂状态
};
```

##### 🧑‍💻 通俗说明

想象每个智能体都持有一份 **标准化的状态报告表**，表格结构由 `systemVars` 统一规定。

- 在当前控制周期，每个智能体可以填写自己的报告；并可按需查阅其他智能体在 **上一周期提交的报告副本**；
- 每个周期结束时，所有智能体将更新后的本地报告 **广播给其他所有智能体**；
- 下一周期开始前，每个智能体将处理收到的广播消息，完成状态同步。

> 注意：这不是一块共享内存，而是 **分布式副本 + 周期性同步（周期极短，可视作实时值）**。相关同步机制由语言本身实现，用户无需处理。

**每个智能体都能读取其他智能体的系统变量（基于最新同步的副本），故使用 DSL 刻画场景逻辑时，可基于此进行条件判断与决策，实现多智能体行为的协同。**

##### 🌰 举个栗子

假设 `arm_fault` 是一个用于协同决策的故障标志变量，收集机械臂 `arm1` 在当前周期检测到异常时会执行：

```c
this->arm_fault[this->id] = 1;  // 仅修改自己的系统变量副本
```

在下一周期，其他智能体（如传送带 `belt`）即可通过 `arm1->arm_fault` 读取该值，并据此调整行为。例如：

```c
while(arm1->arm_fault == 0) MoveConveyor[belt](0.2);
StopConveyor[belt]();
```

下面也给出访问其他智能体的系统变量的示例：

```c
arm1->arm_fault			// 收集机械臂 arm1 的故障标志
arm2->collected_count	// 收集机械臂 arm2 已收集的物品数量
order->factory_state	// 订单系统 order 的工厂状态
```



#### `systemScene` —— 调用系统入口场景

##### 📌 示例

```c
systemScene = CollectMission[belt, arm1, arm2, order](5.0， 1.0);
```

##### 🧑‍💻 通俗说明

这是你的“导演开机指令”🎬：

> “系统启动，执行 `CollectMission` 这个场景，参与的演员是 `belt`、`arm1`、`arm2`、`order`，参数是目标数量 5.0 和物品间距 1.0。”

##### 📌 关键点

- `systemScene` 所调用的场景，必须在后续定义；
- 场景调用时，传递的 Agent 实例个数、类型必须与其场景定义匹配，传递的 Agent 名字必须在 `agents` 中定义；
- 场景调用时，传递的场景参数个数、类型必须与其场景定义匹配**（当前场景参数仅支持 double 类型）**。

场景的具体定义和调用方式在后续 Part3 `scene` 模块中介绍。



####  `monitors` —— 声明系统监控模块

##### 📌 示例

```c
monitors = {
    check_arm_state,
    check_conveyor_wait,
    check_arm_low_battery
};
```

##### 🧑‍💻 通俗说明

这是你的“安全监督员名单”。你告诉系统：

> “请根据这些监控器的绑定规则，在系统运行时的合适场景和合适时机启用它们；如果监控到风险，请立即按绑定的容错策略处理。”

每个监控器的具体监控、场景绑定和容错逻辑定义方式在后续 Part4 `monitor` 模块中介绍。



## Part 2：功能定义（`agentType`）

`agentType` 是 DSL 中用于描述智能体基础功能的 **智能体类型定义**，规定了其支持的基础控制模式（`modes`）、容错模式（`faultToleranceModes`）、默认控制模式（`defaultMode`）以及智能体内部变量（`vars`）。

### 1. 总体结构概览

#### 用户语法（伪代码）

```c
agentType <TypeName> {
    modes = { <Mode1>, <Mode2>, ... };
    faultToleranceModes = { <FaultMode1>, ... };  // 可选，可以不存在容错模式
    defaultMode = { <DefaultMode> };
    vars:
        // C语言形式的变量定义
        <type> <var_name>;
        <type> <array_name>[N];
        ...
}
```

#### 完整示例

```c
agentType CollectArm {
    modes = {Idle, Grasping, Releasing, AdjustingAngle};
    faultToleranceModes = {Restarting};
    defaultMode = {Idle};
vars:
    int timestep;
    double timer;
    int counter;
    // 设备句柄
    WbDeviceTag hand_motors[3];
    WbDeviceTag ur_motors[4];
    WbDeviceTag object_sensor;
    WbDeviceTag position_sensor;
    WbDeviceTag emitter, receiver;
    double speed;
    double object_distance;
    // 当前角度、目标角度和偏差，用于判断 AdjustingAngle 是否到位
    double current_wrist_position;
    double target_wrist_position;
    double wrist_error;
    double target_joint[4];
    // 机械臂与传送带平行时的位置参数值
    double parallel_joint[4];
    double parallel_wrist_position;
    // 机械臂收集时，释放物品的位置参数值
    double collecting_joint[4];
    double collecting_wrist_position;
    // 控制机械爪开合
    double gripper_close_position;
    double gripper_open_position;
    // 模拟电量和重启时间
    double battery_level;
    double restarting_start_time;
    int previous_mode;
    int local_collected_cans;
    char buffer[256];
}
```

> 🧑‍💻 使用者视角：
> “我定义了一种叫 CollectArm 的收集机械臂类型，它有 4 种基础控制模式、1 种重启容错模式，每次原子场景开始和结束时都处于 Idle 状态，并且自带传感器、机械爪、电量和计数等变量。”



### 2. 各组成部分详解

#### `modes` —— 定义基础控制模式

##### 📌 示例

```c
modes = {Idle, Grasping, Releasing, AdjustingAngle};
```

##### 🧑‍💻 通俗说明

你可以把 `modes` 想象成这个 Agent 的“技能清单”🎮：

> “我这台收集机械臂能干嘛？—— 能空闲等待、能抓取、能旋转、能释放。”

这些“技能”就是它的**基本运行模式**。在执行场景时，系统会通过命令它“切换到某个控制模式去运行”来完成特定动作。

##### 📌 关键点

- 模式是原子的、互斥的（同一时间下同一个 Agent 只能处于一个模式）；
- 模式切换由场景逻辑或监控触发驱动；
- 每个模式内部有自己的控制算法（智能体设备出厂时，其基础控制模式通常已被编码实现）。

**注意：本实验中，框架代码内已包含各模式的控制算法实现，参与者无需编码实现底层控制算法。**



#### `defaultMode` —— 定义默认模式

##### 📌 示例

```c
defaultMode = {Idle};
```

##### 🧑‍💻 通俗说明

每个智能体通常都有一个**默认控制模式**（例如机械臂的空闲 `Idle`），用于在未接收指令时保持稳定状态。

因此，当你为某类智能体构造“原子小场景”时，请记得遵循“场景开始执行和结束执行时，智能体都处于默认模式“。

##### 🌰 举个栗子

定义一个“分拣一次物品”的原子场景：

> 场景开始时，机械臂处于 `Idle` 模式；
> 执行过程中可临时切换至 `Grasping`、`AdjustingAngle`、`Releasing` 等模式；
> 场景结束时，必须切换恢复为 `Idle` 模式。

这样做的目的是为了确保 **场景边界状态可控**，避免上一个场景的状态影响污染下一个场景。

📌 **关键点**

 - `defaultMode` 必须是 `modes` 中的一个基础控制模式（不可为下文的容错模式⚠️）；
 - 在场景定义中，每个原子场景必须以智能体的默认模式开始和结束；
 - 编译器也会自动检查原子场景中的模式切换序列是否满足“首尾均为 defaultMode”。



#### `faultToleranceModes` —— 定义容错模式

##### 📌 示例

```c
faultToleranceModes = {Restarting};
```

##### 🧑‍💻 通俗说明

这是智能体的“应急技能包”：

> “正常情况下我不用这些模式，但万一出事了（比如机械臂状态异常、电量过低、产线需要暂停），我就立刻切到 Restarting 或 Waiting 这类容错模式来恢复或等待。”

这些模式 **只在监控器触发容错流程时才会被激活**，平时场景逻辑不能主动调用。

##### 📌 关键点

- **容错模式** 与 **基础控制模式** 必须隔离（faultToleranceModes ∩ modes = ∅⚠️）；
- 常规场景定义中禁止直接切换至容错模式；
- 监控器触发容错处理时切换到的模式必须属于容错模式（详见 `monitor` 定义）。



#### `vars` —— 定义智能体内部变量

##### 📌 示例

```c
vars:
    int timestep;
    double timer;
    double wrist_error;
    double target_joint[4];
```

##### 🧑‍💻 通俗说明

这是 Agent 的 “私人笔记本”📓：

> “我在运行过程中需要记录哪些数据？—— 当前时间、目标角度、当前误差、传感器读数、局部计数……”

这些变量 **只有自己能读写**，别的 Agent 不能直接访问**（想通信请用 `systemVars`）**。

智能体内部变量支持 C 语言基础类型（int, double...）、数组、结构体、指针。



## Part3：场景定义（`atomicScene`/ `serialScene`/ `parallelScene`）

### 1. 总体结构概览

DSL 中的场景分为原子场景与复合场景两类，关键词及其作用如下：

| 类型                 | 关键词         | 作用/含义                                                    | 作用域                              |
| -------------------- | -------------- | ------------------------------------------------------------ | ----------------------------------- |
| **原子场景**         | `atomicScene`   | 定义原子场景下，单个 Agent 的控制模式切换序列（包含模式切换条件与切换动作） | 一或多个同一类型的 agent             |
| **复合场景（串行）** | `serialScene`   | 多个子场景串行执行，前一个子场景完成后下一个启动，最后一个子场景完成时该复合场景完成 | 多个指定类型的 agent（可跨类型） |
| **复合场景（并行）** | `parallelScene` | 多个子场景同时启动，并行执行，所有子场景均完成时该复合场景完成 | 多个指定类型的 agent（可跨类型）     |

##### 🧑‍💻 通俗比喻

> - `atomicScene` = 为某类演员设计“独舞动作”，比如“抓取 → 旋转 → 释放”；
> - `serialScene` = “流水线编排 1 号”：传送带先移动，机械臂再分拣；
> - `parallelScene` = “流水线编排 2 号”：输送流程和采集流程同时运行，直到共同满足结束条件。



场景是 DSL 中组织系统行为的核心构件。

- 原子场景 **`atomicScene`** 旨在为**单个智能体**构建一种**内部执行逻辑**，通过预设的模式序列及其切换条件、切换动作，形成智能体在不同控制模式间切换的状态机式行为控制流；
- 复合场景 **`serialScene`** 与 **`parallelScene`** 旨在为**多智能体**构建一种**宏观协同流程**，分别实现子场景的串行编排与并行协调，其内部可显式地包含 `if`、`while` 等控制流结构。



### 2. 原子场景（`atomicScene`）—— 单 Agent 的状态机式行为控制流

#### 1. 用户语法（伪代码）

```c
atomicScene <sceneName>[<agentType>](double p0, ...) {
    <defaultMode>(<cond0>) { <reset0> } 
    -> <mode>(<cond1>) { <reset1> }
    -> ...
    -> <defaultMode>;
}
```

**注意**：

- **场景参数**（如此处 `double p0` ）个数任意、可为零，当前仅支持 **double** 类型；
- **defaultMode** 为 agentType 的默认模式，**mode** 为 agentType 的一个基础控制模式（不可为容错模式）。



#### 2. 各组成部分详解

##### 📌 示例

```c
atomicScene CollectCan[CollectArm]()
{
    Idle(this->object_distance < 500) {
        this->counter = 20;
        this->gripper_close_position = 0.90;
    } -> Grasping(this->counter <= 0) {
        this->target_joint[0] = this->collecting_joint[0];
        this->target_joint[1] = this->collecting_joint[1];
        this->target_joint[2] = this->collecting_joint[2];
        this->target_joint[3] = this->collecting_joint[3];
        this->target_wrist_position = this->collecting_wrist_position;
    } -> AdjustingAngle(this->wrist_error < 0.05) {
        this->counter = 20;
        this->gripper_open_position = 0.0;
    } -> Releasing(this->counter <= 0) {
        this->target_joint[0] = this->parallel_joint[0];
        this->target_joint[1] = this->parallel_joint[1];
        this->target_joint[2] = this->parallel_joint[2];
        this->target_joint[3] = this->parallel_joint[3];
        this->target_wrist_position = this->parallel_wrist_position;
        this->local_collected_cans = this->local_collected_cans + 1;
    } -> AdjustingAngle(this->wrist_error < 0.05) {
        
    } -> Idle;
}
```

##### 🧑‍💻 通俗说明

> 原子场景是给单个 Agent 写的“复杂动作分解说明书”。例如，你要让收集机械臂完成“一次收集”，可以分成几步：
>
> 1. 首先处于空闲模式（Idle）；
> 2. 检测到物品到来，this->object_distance < 500，进入抓取模式（Grasping）；
> 3. 抓取完成后，旋转到收集方向（AdjustingAngle）；
> 6. 旋转到位后，释放物品（Releasing）；
> 5. 释放物品后，回到与传送带平行方向（AdjustingAngle）；
> 6. 回到空闲模式（Idle）

##### 📌 关键点

- 原子场景对所有 AgentType（`[]` 中指定）类型的 Agent **通用**；
- Agent 执行原子场景时，依次运行指定模式，**首尾模式必须**是 `defaultMode`（这里是 `Idle`）；
- 模式之间定义模式切换条件及切换时需执行的变量重置动作，当条件满足时执行重置并切换至下一模式。



#### 3. 原子场景变量作用域总则（重要！）

 在 `atomicScene` 的场景体内（包括跳转条件、重置赋值语句），**允许访问的合法变量仅限以下两类**：

1. **当前场景的输入参数**（如 `distance`、`period`）；
2. **当前 agent 的内部变量**（通过 `this->xxx` 访问，如 `this->object_distance`, `this->battery_level`）。

❌ **禁止访问**：其他 Agent 的内部变量（如 `arm1->target_angle`）；系统变量（如 `arm1->arm_fault`）；未声明的标识符或全局变量。

⚠️ **为什么？** 原子场景是“演员的独白”，只关注自身状态与外部传入的指令，不感知全局或其他角色状态，不涉及协作。若允许读取其他 agent 数据或 `systemVar`，将破坏其封装性，导致其行为不可预测、难以复用。



### 3. 复合场景（`serialScene` / `parallelScene`）—— 多 Agent 的场景协同编排

#### 1. 总体结构

##### 用户语法（伪代码）

```c
<sceneType> <sceneName>[<agentType> name1, <agentType> name2, ...](double p0, ...) {
    <sceneStatement_1>;
    <sceneStatement_2>;
    ...
}
```

- `<sceneType>` 可以是 `serialScene` 或 `parallelScene`；
- 智能体参数名（如 `name1`）为场景内局部名称，类似**函数形参**，而非系统中某个具体智能体的实际名称；
- 场景参数（如 `double p0` ）个数任意、可为零，当前仅支持 **double** 类型；
- `<sceneStatement>` 可以是以下三种类型的子场景：
   1. `sceneCall`：直接调用一个场景；
   2. `while(cond) sceneCall`：循环执行一个场景；
   3. `if(cond1) sceneCall1   elif(cond2) sceneCall2   else sceneCall3`：条件执行一个场景。

##### 示例

```c
serialScene CollectCycle[ConveyorBelt belt, CollectArm arm1, CollectArm arm2, OrderSystem order](double distance) {
    // sceneCall示例：传送带先前进 distance 距离
    MoveConveyor[belt](distance);

    // if语句示例：根据 factory_state 选择任务执行
    if(order->factory_state ...) CollectCan[...]();
    elif(order->factory_state ...) CollectCan[...]();
}

serialScene CollectMission[ConveyorBelt belt, CollectArm arm1, CollectArm arm2, OrderSystem order](double target_count, double distance) {
    // while语句示例：只要 arm1 和 arm2 的处理数量未达到目标值，就持续执行收集循环
    while(arm1->collected_count + arm2->collected_count < target_count)
        CollectCycle[belt, arm1, arm2, order](distance);
}
```

> 🧑‍💻 使用者视角：
> “我定义了一个小型收集产线场景：传送带和机械臂协同完成一轮收集，采用系统变量 factory_state 选择进行收集的机械臂；系统持续重复该场景，直到收集数量达到目标值。”



#### 2. 各组成部分详解

##### 场景调用（sceneCall）

###### 📌 示例

```c
// 原子场景的定义
atomicScene MoveConveyor[Conveyor](double distance) {
    // 场景体
}

// 原子场景的调用
MoveConveyor[belt](0.4);

// 复合场景的定义
serialScene SortCycle[Conveyor belt, CollectArm arm](double distance) {
    // 场景体
}

// 复合场景的调用
SortCycle[belt, arm](0.4);
```

###### 🧑‍💻 通俗说明

场景的调用就像 **“点名让演员一同上台表演各自的既定节目”** 🎬：

> “请 `belt` 这条 Conveyor 传送带执行名为 `MoveConveyor` 的动作，移动距离为 0.4 米。”

若一次原子场景调用中传入多个同类型 Agent，则它们会同时开始执行该原子场景，并在全部完成后，该场景调用才结束。

###### 📌 关键点

- 被调用的场景可以是 **原子场景** 或 **复合场景**。
- **原子场景**（如 `MoveConveyor`）为某一类智能体（`agentType`）的通用行为模板。
  - 定义时：仅指定智能体类型（如 `[Conveyor]`），不绑定具体实例；
  - 调用时：可传入 **任意数量（≥1）** 的该类型智能体；
  - 所有传入的智能体 **同时开始执行** 该场景，并在**全部完成后**该场景结束。
- **复合场景**（如 `SortCycle`）在定义时必须 **显式声明每个智能体参数的类型和名称**（如 `[Conveyor belt, CollectArm arm]`）。
  - 场景定义中：智能体标识符（如 `belt`、`arm`）仅在场景体内有效，作用域类似函数形参；
  - 调用时：必须按顺序提供**数量及类型均匹配**的智能体实例；
  - 若为 **串行场景**（`serialScene`），子场景按顺序依次执行，最后一个子场景结束时该复合场景结束；
  - 若为 **并行场景**（`parallelScene`），所有子场景将**同时开始执行**，全部子场景完成时该复合场景结束。
- 所有 **场景定义中仅支持 `double` 类型的场景参数**，调用时参数的数量和顺序必须与定义完全一致。



##### `while` 循环块

###### 📌 示例

```c
while(arm1->collected_count < target_count)
    CollectCycle[belt, arm1, arm2, order](distance);
```

###### 🧑‍💻 通俗说明

这是“只要条件满足，就一直重复这个场景”：

> “只要收集机械臂 arm1 已收集数量还没有达到目标值，就持续执行收集任务 CollectCycle。”

###### 📌 关键点

- `while` 的 condition 条件中，只能使用系统变量和当前复合场景的参数；
- 循环体只能是一个 `sceneCall`，不能是多个语句，不支持花括号；
- 每次 `sceneCall` 调用的场景 **完全执行完毕后**，才会重新判断条件。

> ⚠️ 重要：
>
> - 不是传统 while 循环！它是“场景级循环”，不是指令级循环；
> - 想循环执行多个场景？→ 封装成一个 `serialScene` 再调用！



##### `if-elif-else` 条件分支块

###### 📌 示例

```c
if(order->factory_state == 0) CollectCan[arm1]();
elif(order->factory_state == 1) CollectCan[arm2]();
```

###### 🧑‍💻 通俗说明

这是“根据情况选一个场景做”：

> “如果订单类型是 0，就让 arm1 进行收集；如果订单类型是 1，就让 arm2 进行收集。”

###### 📌 关键点

- `if-elif-else` 的 condition 条件中，只能使用系统变量和当前复合场景的参数；
- 分支体只能是一个 `sceneCall`，不能是多个语句，不支持花括号；
- **条件只判断一次**！不是持续监控 —— 想持续？→ 用 `while` 包裹，或在循环中重复执行该分支场景；
- `elif` 和 `else` **可选**，分支块中可只写 `if`。

> ⚠️ 重要：
>
> - 这不是声明式的规则说明（例如在系统运行时不断监测条件变化，if 条件满足则实时响应），而是类似 C/C++ 等命令式编程语言，在程序执行到这一行时进行一次条件判断，并立即执行对应场景。



#### 3. 复合场景变量作用域总则（重要！）

在 `serialScene` / `parallelScene` 的场景体内（包括 `while` 条件、`if` 条件、**场景调用参数**）：

**允许访问的合法变量仅限以下两类**：

1. **当前复合场景的场景参数**：如 `target_count`, `distance`, `period`；
2. **系统变量**：如 `arm1->collected_count`, `arm2->arm_fault`, `order->order_type`。

❌ **禁止访问**：某个 Agent 的内部变量（`this->xxx`）。

**⚠️ 为什么？** 复合场景以“导演视角”协调多个 agent 协同。循环/分支的条件必须基于**全局一致的系统级同步状态变量**（systemVars），确保所有参与的 agent **“看到同一个世界”**，从而保障子场景的协同。若允许访问单个 agent 的内部变量（`this->`），会导致本应协作的多个 agent 因本地状态不同而控制流或场景参数不同 → 系统行为分裂、难以协作且不可预测。



## Part 4：监控与容错机制定义（`monitor`）

### 1. 总体结构概览

#### 用户语法（伪代码）

```c
monitor <monitorName>() {
    bind(<scene>, <point>, <action>);
    bind(<scene>, <point> || <point> || ..., <action>); // 可以通过 || 绑定任意多个监控点 <point>
    ...
}
```

`monitor` 关键字用于定义系统中某一监控器（`system` 中声明）的监控触发时机与容错处理逻辑，其中：

- `bind` 关键字将当前监控器与特定场景（scene）、某类智能体的一或多个监控点（point）以及一个容错动作（action）绑定，表示在相应场景的相应监控点启用该监控器，监控器发现异常则执行相应的容错处理动作；
- 监控点 `<point>` = `before(agentType.mode)` | `after(agentType.mode)` | `inside(agentType.mode)`；
- 容错动作 `<action>` = `switchTo(faultToleranceMode)` | `<faultToleranceFunction>`。
   - `switchTo` 用于快速切换至对应 agentType 中定义的某一预设容错模式；
   - `<faultToleranceFunction>` 为自定义函数，用于执行用户自定义的容错处理逻辑。

#### 示例

```c
// 监控器1：分拣机械臂状态监控
monitor check_sort_arm_state() {
    // 只在 CollectMission 场景中生效：
    // 只要 CollectArm 类型智能体处于 Grasping 模式内，就持续监测
    // 如果发现异常，切换到 Restarting 容错模式。
    bind(
        CollectMission,
        inside(CollectArm.Grasping),
        switchTo(Restarting)
    );
}

// 监控器2：低电量检查
monitor check_battery_before_grasping() {
    // 在 CollectMission 场景中，进入 Grasping 模式前检查一次电量
    // 如果发现低电量，调用 reportLowBattery 方法
    bind(
        CollectMission,
        before(CollectArm.Grasping),
        reportLowBattery
    );
}
```

> 🧑‍💻 使用者视角：
> “我有 2 个监控器：一个管机械臂运行状态，一个管电量。我设置它们只在 `CollectMission` 场景中、在特定控制模式或模式切换点自动介入，保障系统安全。”



### 2. 各组成部分详解

#### `monitor` —— 系统全局监控器

##### 📌 示例

```c
monitor check_sort_arm_state() {
    bind(CollectMission, inside(CollectArm.AdjustingAngle), switchTo(Restarting));
}

monitor check_battery_before_grasping() {
    bind(CollectMission, before(CollectArm.Grasping), reportLowBattery);
}
```

##### 🧑‍💻 通俗说明

你可以把 `monitor` 想象成布置在产线上的 “安全摄像头 + 自动调度员”🚦：

> “我不直接参与生产，但我盯着每一个相关组件。
>
> 如果看到某类机械臂正在旋转，我就持续检查它是否异常；
>
> 一旦发现风险，立刻强制其切到重启恢复模式。
>
> 如果看到某类机械臂即将抓取物品，我就检查一下当前电量；
>
> 如果电量不足，则调用 `reportLowBattery` 容错函数记录或上报。”

##### 📌 关键点

- 一个 `monitor` 内可包含多个 `bind` 规则，根据监控场景、监控时机不同，可调用不同的容错处理动作；
- DSL 编译器生成代码时，一个 `monitor` 会被编译成一个“监控函数”，对该监控函数的调用和对应的容错处理，会根据其中的 `bind` 规则自动实现；
- `monitor` 必须在 `system` 的 `monitors` 列表中显式声明才会生效。



#### `bind(...)` —— 监控规则绑定

##### 语法结构

```c
bind(<scene>, <points>, <action>);
```

##### `scene` —— 监控绑定的场景范围

`<scene>` 指定当前监控规则绑定到哪个场景。监控器只会在该场景展开后的对应监控点中被织入。

###### 📌 示例

```c
bind(CollectMission, inside(CollectArm.AdjustingAngle), switchTo(Restarting));
```

##### 🧑‍💻 通俗说明

> “这个监控规则只在 `CollectMission` 场景中生效。即使系统中其他场景也包含 `CollectArm.AdjustingAngle`，如果没有绑定到那些场景，这条规则也不会自动应用到它们。”

##### 📌 关键点

- `<scene>` 必须是已定义的 `atomicScene`、`serialScene` 或 `parallelScene` 名称；
- 通过场景绑定，可以让同一个 Agent 类型在不同场景中使用不同监控策略；
- 若希望多个场景中使用同一监控逻辑，可以在同一个 `monitor` 中写多条 `bind` 规则，分别绑定到不同场景。

##### `points` —— 监控触发时机

- 支持通过 `||` 来组合多个监控点；
- 监控点作用于 `<agentType>.<mode>`（如 `CollectArm.AdjustingAngle`），可以是以下三种类型：

| 类型     | 触发时机                                                     |
| -------- | ------------------------------------------------------------ |
| `before` | **即将进入**该模式之前                                       |
| `after`  | **刚离开**该模式之后                                        |
| `inside` | **处于该模式期间**，即在该模式下的每个控制周期均会触发监控检查 |

**示例**

```c
bind(    CollectMission,
    	before(CollectArm.Grasping) || after(CollectArm.Releasing),
    	reportArmStatus );
```

> 🧑‍💻 通俗说明：
> “在 `CollectMission` 场景中，任意 CollectArm 类型智能体即将进入 Grasping 模式之前，或者刚离开 Releasing 模式之后，都触发当前监控器做一次检查。”

**注意**

> - 每个监控点均绑定到**智能体类型**，而**非具体的智能体实例**；
> - `<agentType>.<mode>` 必须为已定义的智能体类型及其基础控制模式；
> - `||` 表示逻辑“或” —— 任一监控点下发现异常，均执行相应容错处理的 action。



#####  `action` —— 容错处理动作

支持以下两种容错处理方式：

| 类型                     | 语法/示例                        | 语义                     | DSL编译器处理方式                                            |
| ------------------------ | -------------------------------- | ------------------------ | ------------------------------------------------------------ |
| `switchTo(容错模式名)` | `switchTo(Restarting)` | **切换到指定的容错模式** | 在生成的代码框架中自动注入容错模式切换逻辑的代码             |
| 自定义的容错函数名       | `reportLowBattery`                 | **调用指定的容错函数**   | 自动生成调用位置；若容错函数尚未实现，则在生成代码中预留接口，用户后续可手动填充 |

**对比示例**

```c
// 方式1：直接切换到容错模式 → 系统自动处理
bind(CollectMission, inside(CollectArm.AdjustingAngle), switchTo(Restarting));

// 方式2：直接调用容错处理函数 → 用户可在函数中实现记录日志、报警等逻辑
bind(CollectMission, before(CollectArm.Grasping), reportLowBattery);
```

> 🧑‍💻 通俗说明：
>
> - `switchTo(...)` 就像“一键启动应急协议”，系统帮你切换到容错模式；
> - 容错处理函数就像“呼叫专家手动处理”，你需要自己写怎么报警、怎么记录日志等等。

**注意**

> - `switchTo(X)` 中的 `X` 必须 ∈ 对应 agentType 的 `faultToleranceModes`；
> - 自定义的容错处理函数名需全局唯一，且不能与 DSL 关键字冲突。



# 第三章：DSL Parser 调试说明

## 解析器语法报错说明

**解析器注释支持**：当前支持使用 `//` 进行单行注释。从 `//` 开始至行尾的内容将被解析器忽略，不会参与语法分析。

**报错提示说明**：考虑到 `;` 和 `}` 缺失是高频语法错误，解析器在语法规则中显式匹配缺失情况并给出明确错误提示，例如：

```c
Syntax Error: Missing '}' of modes definition at line 15.
Syntax Error: Missing ';' after modes definition at line 15.
```

在这之外，解析器**均采用 “遇到第一个非法 token 即报错”**的策略，报错格式统一为：

```c
Syntax Error: invalid token "xxx" at line N.
```

**报错的 token 是解析器碰到的第一个无法被语法规则读入的 token。**

##### 示例1

语法错误：智能体 modes 定义末尾缺少 `;`

```c
modes = {Idle, Grasping, AdjustingAngle, Releasing}
faultToleranceModes = {Restarting};
```

报错信息为：

```c
Syntax Error: invalid token "faultToleranceModes" at line 17.
Syntax Error: Missing ';' after modes definition at line 16.
```

说明：解析器在第16行读取完 `}` 后，期待 `;`，但实际遇到的是 `faultToleranceModes`，因此判定该 token 非法。同时，解析器根据上下文补充提示缺失分号，帮助用户快速定位问题根源。



##### 示例2

语法错误：原子场景中 `[]` 内部只能声明一个 AgentType，不能带变量名

```c
atomicScene SortOneItem[CollectArm arm]()
{
    ...
}
```

报错信息为：

```c
Syntax Error: invalid token "arm" at line 41.
```

说明：解析器在 `[]` 内成功识别 `CollectArm` 为合法 AgentType，但后续遇到 `arm`，发现不符合语法规则，因此立即报错。

正确写法应为：

```c
atomicScene SortOneItem[CollectArm]()
{
    ...
}
```



##### 示例3

语法错误： `bind` 语句缺少场景参数。

```c
monitor check_sort_arm_state()
{
    bind(inside(CollectArm.AdjustingAngle), switchTo(Restarting));
}
```

报错信息为：

```c
Syntax Error: invalid token "inside" at line 172.
```

说明： `bind` 的第一个参数必须是场景名称，完整结构应为：

```c
bind(CollectMission, inside(CollectArm.AdjustingAngle), switchTo(Restarting));
```

解析器读取到关键字 `inside` ，试图将其作为场景名称，发现结构不匹配。



##### 示例4

语法错误：设置容错机制时，模式切换关键字 `switchTo` 拼写错误，误写为 `switchto`

```c
monitor check_sort_arm_state()
{
    bind(CollectMission, inside(CollectArm.AdjustingAngle), switchto(Restarting));
}
```

报错信息为：

```c
Syntax Error: invalid token "(" at line 152.
```

说明：`bind` 语句中若第三参数为关键字 `switchTo`，应后接模式名（如 `Restarting`）；但解析器根据语法将 `switchto` 视为**用户自定义的容错函数名**。自定义容错函数名后应直接结束 action，而此处紧跟 `(`，导致语法冲突，故在 `(` 处报错。



## 用户调试建议

当你看到语法错误时，请按以下步骤排查：

1. **定位报错行**：查看报错指出的行号；
2. **查看报错 token**：报错指出的 token 是“第一个非法 token”，因此，实际错误原因可能出现在它之前的 1~2 个 token 处；
3. **往前检查 1~2 个 token**：常见错误如：缺少 `;`、`}`、括号不匹配、多余参数等；
4. **对照语法规则** —— DSL 手册中该语句的完整语法定义、示例和注意事项，逐项比对结构是否匹配；
5. **特别检查旧版 Task 写法** —— 新版 DSL 使用 `Scene` 相关关键词，请确认是否误写了 `systemTask`、`atomicTask`、`serialTask`、`parallelTask` 等旧关键词。

<div style="page-break-after: always;"></div>

# 附录：BNF语法

## Part 1：系统定义（`system`）

```bnf
system_def       : SYSTEM '=' '{' agents_def system_vars_def system_scene_def monitor_list_def '}' ';'
agents_def       : AGENTS '=' '{' agent_list '}' ';'
agent_list       : agent_entry (',' agent_entry)*
agent_entry      : IDENTIFIER ':' IDENTIFIER
system_vars_def  : SYSTEM_VARS '=' '{' var_decl_list '}' ';'
var_decl_list    : var_decl (';' var_decl)* ';'?   // 允许尾随分号
var_decl         : TYPE IDENTIFIER ('[' INT ']')?  // 支持数组
system_scene_def : SYSTEM_SCENE '=' scene_call ';'
scene_call       : IDENTIFIER '[' agent_name_list ']' '(' expr_list? ')'
agent_name_list  : IDENTIFIER (',' IDENTIFIER)*
monitor_list_def : MONITORS '=' '{' identifier_list '}' ';'
identifier_list  : IDENTIFIER (',' IDENTIFIER)*
```

> - 所有名称（Agent、变量、场景、监控器）在 `system` 作用域内唯一；
> - `agent_entry` 中的 `<type>` 必须是后续通过 `agentType` 定义的有效类型；
> - `scene_call` 中的 `<SceneName>` 必须是在后续定义的有效场景；
> - `monitors` 列表中的名称必须与后续 `monitor` 定义一一对应。

## Part 2：功能定义（`agentType`）

```bnf
agent_defs             : agent_def (agent_def)*
agent_def              : AGENT_TYPE IDENTIFIER '{' agent_body '}'
agent_body             : modes_def fault_tolerance_modes_def? default_mode_def vars_def?

modes_def              : MODES '=' '{' identifier_list '}' ';'
fault_tolerance_modes_def : FAULT_TOLERANCE_MODES '=' '{' identifier_list '}' ';'
default_mode_def       : DEFAULT_MODE '=' '{' identifier_list '}' ';'

vars_def               : VARS var_list?
var_list               : var_decl (var_decl)*
var_decl               : type declarator_list ';'
declarator_list        : declarator (',' declarator)*
declarator             : pointer? IDENTIFIER array_dims?
pointer                : '*' pointer?   // 支持多级指针
array_dims             : ('[' INTEGER ']')*

type                   : INT_TYPE
                       | FLOAT_TYPE
                       | DOUBLE_TYPE
                       | CHAR_TYPE
                       | IDENTIFIER     // 自定义结构体类型，如 WbDeviceTag 等
identifier_list        : IDENTIFIER (',' IDENTIFIER)*
```

> - 每个 `agentType` 创建一个新 Agent 类型；
> - `modes`、`faultToleranceModes`、`defaultMode` 中的标识符构成该类型的“模式集合”；
> - 所有模式名在当前 `agentType` 内必须唯一；
> - `defaultMode` 必须是 `modes` 的子集（非空，通常为单元素）；
> - `faultToleranceModes` 与 `modes` 必须无交集（互斥）；
> - `vars` 中声明的变量构成该类型“智能体的内部变量”，作用域仅限于该 Agent 内部。

## Part3-1：原子场景定义（`atomicScene`）

```bnf
atomic_scene_def      : ATOMIC_SCENE IDENTIFIER '[' IDENTIFIER ']' '(' param_list ')' '{' mode_steps ';' '}'

param_list            : /* empty */
                      | param_items
param_items           : DOUBLE_TYPE IDENTIFIER (',' DOUBLE_TYPE IDENTIFIER)*

mode_steps            : mode_step (ARROW mode_step)*
mode_step             : IDENTIFIER
                      | IDENTIFIER '(' condition ')' '{' assignments '}'

condition             : expr  // 表达式，仅允许访问智能体内部变量/场景参数
assignments           : assignment (';' assignment)* ';'?  // 赋值语句列表
assignment            : lvalue '=' expr
lvalue                : THIS_PTR IDENTIFIER ('[' expr ']')?  // this->var 或 this->arr[i]
```

> - `<agentType>` 必须是已定义的 `agentType`；
> - 起始模式和结束模式必须属于该 `agentType` 的 `defaultMode` 集合；
> - 中间模式必须属于 `modes`（不能是 `faultToleranceModes`）；
> - `condition` 和 `assignment` 中只能使用：场景参数、`this->` 内部变量。

## Part3-2：复合场景定义（`serialScene` / `parallelScene`）

```bnf
composite_scene_def   : SERIAL_SCENE IDENTIFIER '[' agent_param_list ']' '(' param_list ')' '{' composite_body '}'
                      | PARALLEL_SCENE IDENTIFIER '[' agent_param_list ']' '(' param_list ')' '{' composite_body '}'

agent_param_list      : /* empty */
                      | agent_param (',' agent_param)*
agent_param           : IDENTIFIER IDENTIFIER  // Type Name

composite_body        : scene_stmt (';'? scene_stmt)* ';'?  // 允许尾随分号

scene_stmt            : scene_call ';'
                      | while_stmt
                      | if_stmt

scene_call            : IDENTIFIER '[' identifier_list ']' '(' expr_list ')'
identifier_list       : IDENTIFIER (',' IDENTIFIER)*
expr_list             : /* empty */
                      | expr (',' expr)*

while_stmt            : WHILE '(' condition_part ')' scene_call ';'
if_stmt               : if_clause elseif_clauses? else_clause?
if_clause             : IF '(' condition_part ')' scene_call ';'
elseif_clauses        : ELSE_IF '(' condition_part ')' scene_call ';' elseif_clauses?
else_clause           : ELSE scene_call ';'

condition_part        : expr  // 表达式，仅允许访问系统变量/场景参数
```

> - `agent_param` 中的类型必须是已定义的 `agentType`；
> - `scene_call` 的目标场景必须存在，且 Agent 类型、参数数量/类型匹配；
> - `while` / `if` 的 condition 只能访问 `agentName->systemVar`（跨 Agent 同步变量）和场景参数；
> - 不支持嵌套 `{}` 块 —— 强制扁平化，鼓励封装复用。

## Part4：系统监控与容错机制定义（`monitor`）

```bnf
monitor_defs         : /* empty */
                     | monitor_def monitor_defs

monitor_def          : MONITOR IDENTIFIER '(' ')' '{' bind_list '}'

bind_list            : (bind_stmt)*

bind_stmt            : BIND '(' IDENTIFIER ',' monitor_points ',' action ')' ';'

monitor_points       : monitor_point (OR monitor_point)*

monitor_point        : BEFORE '(' IDENTIFIER '.' IDENTIFIER ')'
                     | AFTER '(' IDENTIFIER '.' IDENTIFIER ')'
                     | INSIDE '(' IDENTIFIER '.' IDENTIFIER ')'

action               : SWITCHTO '(' IDENTIFIER ')'   // 容错模式跳转
                     | IDENTIFIER                   // 自定义容错函数名
```

> - 每个 `bind` 是一条“场景绑定 + 监控点 + 容错动作”的监听规则；
> - `bind` 的第一个参数必须是已定义的场景名称；
> - `<agentType>.<mode>` 必须指向已定义的 agentType 及其 modes；
> - `switchTo(...)` 的目标必须 ∈ 该 agentType 的 faultToleranceModes；
> - 自定义函数名需全局唯一，且不能与关键字冲突；
> - 所有 monitor 必须在 system 中显式声明才生效。
