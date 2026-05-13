# -*- coding: utf-8 -*-
from docx import Document
from docx.shared import RGBColor
from pathlib import Path
import re
import zipfile


root = Path.cwd()
path = [p for p in root.glob("*.docx") if "第7版" in p.name][0]
doc = Document(path)

old_refs = {}
canonical = [
    p
    for p in root.glob("*.docx")
    if "第一版.docx" in p.name and "批注" not in p.name and "before" not in p.name
][0]
canonical_doc = Document(canonical)
for p in canonical_doc.paragraphs:
    t = p.text.strip()
    m = re.match(r"^\[(\d+)\]\s*(.*)$", t)
    if m and p.style.name.startswith("参考文献"):
        old_refs[int(m.group(1))] = m.group(2)

# New order follows first appearance in the body.
# Keep this list aligned with the actual first appearance of each citation
# in the body. User rule: numbers must increase by first appearance order.
order = [7, 8, 1, 10, 2, 6, 20, 4, 11, 14, 5, 15, 3, 19, 13, 9, 16, 18, 12, 17]
new_num = {orig: i + 1 for i, orig in enumerate(order)}
citation_re = re.compile(r"\[\d+(?:[-,，]\d+)*\]")


def clear_para(p):
    for r in list(p.runs):
        r._element.getparent().remove(r._element)


def set_text(p, text):
    st = p.style
    clear_para(p)
    p.style = st
    run = p.add_run(text)
    run.font.color.rgb = RGBColor(0, 0, 0)
    return p


def set_text_with_cite(p, text, orig_id):
    st = p.style
    clear_para(p)
    p.style = st
    m = re.search(r"([。.!！?？])$", text)
    if m:
        body = text[:-1]
        punct = text[-1]
    else:
        body = text
        punct = ""
    r = p.add_run(body)
    r.font.color.rgb = RGBColor(0, 0, 0)
    c = p.add_run(f"[{new_num[orig_id]}]")
    c.font.superscript = True
    c.font.color.rgb = RGBColor(0, 0, 0)
    if punct:
        pr = p.add_run(punct)
        pr.font.color.rgb = RGBColor(0, 0, 0)
    return p


def strip_cites_in_body():
    ref_seen = False
    for p in doc.paragraphs:
        if p.text.strip() == "参考文献":
            ref_seen = True
        if ref_seen:
            continue
        t = p.text
        nt = citation_re.sub("", t)
        if nt != t:
            set_text(p, nt)


strip_cites_in_body()

intro_edits = {
    "本课题一开始面对的不是": (
        7,
        "本课题一开始面对的不是“如何给设备增加一个语音入口”这样单一的问题，而是如何让一个ESP32-S3终端在桌面场景中同时完成听、说、显示和动作反馈。智能物联网研究中也强调，终端、云端服务和应用场景之间的协同会直接影响设备交互体验。本系统中，设备端要处理麦克风采集、唤醒、编码、屏幕刷新和底座控制，云端则承担识别、生成和语音合成，论文后续的设计和实现都围绕这条分工展开。",
    ),
    "本课题最后落在ESP32-S3": (
        8,
        "本课题最后落在ESP32-S3与esp_vocat板级适配上，主要是被外设和通信条件推着走。ESP32-S3技术资料显示，该系列芯片面向无线连接和丰富外设接入，适合作为低功耗嵌入式终端的主控平台。板子一边接双麦、音频Codec、圆形LCD、触摸芯片和底座串口，一边还要维持Wi-Fi会话；如果控制器资源过紧，音频和显示很难同时推进。现有工程的sdkconfig、CMake配置和esp_vocat目录已经限定了ESP32-S3路线，所以论文把设备端定位为采集、编码、播放、显示与动作执行端，把ASR、LLM和TTS留给云端，通过WebSocket或MQTT+UDP把两端串起来。",
    ),
    "本文所说的多模态交互": (
        1,
        "本文所说的多模态交互，具体对应仓库中的几条链路。ESP-SR资料为ESP32系列设备上的唤醒和语音前端处理提供了实现依据，因此本文把语音入口限定在离线唤醒、AFE处理和后续Opus编码链路上。网络会话由Protocol抽象承接，McpServer把音量、屏幕和底座等能力整理成工具，LVGL与EmoteDisplay负责把状态变化显示到圆屏上；esp_vocat目录中的板级代码再补上触摸、音频分析、番茄钟和睡眠闹钟等功能。后文分析时均以这些模块为边界。",
    ),
}

for p in doc.paragraphs:
    t = p.text.strip()
    for prefix, (orig, text) in list(intro_edits.items()):
        if t.startswith(prefix):
            set_text_with_cite(p, text, orig)
            del intro_edits[prefix]
            break

paras = doc.paragraphs
start = next(
    i
    for i, p in enumerate(paras)
    if p.text.strip().startswith("1.2") and p.style.name.startswith("Heading")
)
stop = next(
    i
    for i, p in enumerate(paras[start + 1 :], start + 1)
    if p.text.strip().startswith("1.3") and p.style.name.startswith("Heading")
)
body_style = next((p.style for p in paras[start + 1 : stop] if p.text.strip()), doc.styles["Normal"])
research = [
    (
        10,
        "从开发框架看，ESP-IDF为ESP32-S3固件提供了构建、组件管理、网络协议栈、NVS、OTA和外设驱动等基础能力。本课题虽然不研究框架本身，但后续所有板级适配、音频服务和协议实现都建立在这一工程环境上。",
    ),
    (
        2,
        "从实时系统组织看，FreeRTOS关于任务、队列、事件和资源管理的机制，可以解释设备端为什么要用异步方式处理音频采集、编码、播放、网络收发和显示刷新。本系统没有把这些流程写成单线程顺序程序，而是让AudioService、Protocol和Application在各自职责内协同。",
    ),
    (
        6,
        "国内关于ESP32-S3桌面智能机器人的研究已经把语音交互、远程控制、多媒体和云端服务放到同一类低成本硬件平台中讨论。该类研究说明，桌面终端的价值不仅在于语音入口，也在于本地反馈和云端能力能否结合起来。",
    ),
    (
        20,
        "面向桌面智能小摆件的研究则更强调LCD触摸显示、音频播放、日历天气和LVGL界面等近桌面场景功能。与这些工作相比，本课题不追求完整生活信息面板，而是围绕圆屏表情、触摸、语音链路和底座动作形成交互闭环。",
    ),
    (
        4,
        "通信协议方面，MQTT研究对连接、订阅、发布、控制报文和QoS机制进行了较细分析。本文后续说明MQTT时，只把它作为本项目控制消息的一条传输路径，不把所有音频数据也笼统写入MQTT通道。",
    ),
    (
        11,
        "智能家居控制系统研究展示了终端节点、网关和云端服务器之间的组织方式，也说明Wi-Fi、FreeRTOS和LVGL可以在嵌入式物联网场景中组合使用。本课题借鉴的是端云分工和界面反馈思路，而不是照搬蓝牙Mesh组网场景。",
    ),
    (
        14,
        "在无线语音传输方向，Opus相关研究指出，语音压缩可以在信道容量受限时降低传输压力，并对实时交互延迟产生影响。本系统采用Opus的目的也在于减轻上行音频负载，使ESP32-S3端更容易连续送帧。",
    ),
    (
        5,
        "低资源流式语音识别研究说明，真实设备上的语音交互会受到算力、数据和实时性约束影响。本文据此把ESP32-S3的职责限定在唤醒、AFE处理、采集、编码和播放反馈上，不把完整ASR模型写成本地运行内容。",
    ),
    (
        15,
        "在远程调用协议方面，JSON-RPC研究较早讨论了以JSON数据描述远程过程调用、同步或异步通信以及中间件扩展的问题。MCP工具调用虽然服务于大模型场景，但本系统中工具名称、参数和返回结果仍然依赖类似的结构化消息思想。",
    ),
    (
        3,
        "MCP相关研究进一步把大模型与外部工具之间的接口规范化，使模型输出能够通过工具调用落到外部系统。本系统中的McpServer正是把设备状态、屏幕、音量、底座动作、番茄钟和睡眠闹钟注册成可调用能力。",
    ),
    (
        19,
        "多模态大模型研究为语音、文本、视觉和外部工具协同提供了更宽的背景。不过本文不声称在ESP32-S3上运行本地多模态模型，只吸收其中端云协作和多模态反馈的思想。",
    ),
    (
        None,
        "综合来看，现有文献已经覆盖了嵌入式平台、实时任务、无线通信、语音压缩、桌面智能硬件和大模型工具接口等方向，但这些方向在实际项目中需要重新组合。本课题的难点正是在组合处：唤醒事件要转成监听状态，PCM数据要按60ms粒度变成Opus负载，协议层要同时处理JSON控制消息和二进制音频，显示模块要跟随Application状态刷新表情，云端下发的MCP调用最终还要落到板级函数。后续章节围绕这些接口关系展开，而不是把文献中的算法或平台功能简单堆叠到论文中。",
    ),
]
existing = [p for p in paras[start + 1 : stop] if p.text.strip()]
stop_para = paras[stop]
for idx, (orig, text) in enumerate(research):
    if idx < len(existing):
        p = existing[idx]
    else:
        p = stop_para.insert_paragraph_before("")
        p.style = body_style
    if orig is None:
        set_text(p, text)
    else:
        set_text_with_cite(p, text, orig)
for p in existing[len(research) :]:
    set_text(p, "")

later_targets = [
    (
        "硬件抽象层负责封装GPIO",
        9,
        "硬件抽象层负责封装GPIO、I2C、I2S、QSPI、UART等外设访问。嵌入式系统设计资料通常把硬件抽象、驱动接入和应用逻辑解耦作为重要开发思路，本文的三层划分也采用了这种处理方式。以esp_vocat为例，板级代码连接了ST77916圆形QSPI LCD、CST816S触摸控制器、ES8311/ES7210音频Codec、PWM背光、充电与电源管理、UART底座控制和触摸传感等资源。上层模块不直接操作这些引脚，而是通过Board、AudioCodec、Display、BaseControl等对象访问。",
    ),
    (
        "服务调度层把分散的硬件能力组织成",
        16,
        "服务调度层把分散的硬件能力组织成可以被Application调用的服务。ESP32物联网智能硬件开发资料中也强调，联网终端需要把外设驱动、网络连接和业务逻辑分层处理，才能降低后续维护难度。AudioService处理采集、前端处理、Opus编解码和播放队列，Protocol封装WebSocket与MQTT+UDP两类会话，McpServer负责工具注册与调用分发，Display和EmoteDisplay管理屏幕刷新、主题以及表情状态。第4章的实现说明主要围绕这一层展开。",
    ),
    (
        "音频从麦克风进入系统后",
        13,
        "音频从麦克风进入系统后，并不是整段缓存完再发送。Opus标准定义了面向实时语音和音频传输的编解码机制，本系统在此基础上把采样数据整理成16kHz单声道PCM并交给Opus编码器。工程里的OPUS_FRAME_DURATION_MS取60，SetComplexity(0)也说明设备端更看重及时送帧。编码后的负载再交给协议层，WebSocket路径使用二进制帧，MQTT方案则把控制和UDP音频分开处理。云端合成的TTS音频返回后，设备端再进入解码和播放队列，图2.2展示的就是这条来回链路。",
    ),
    (
        "语音处理模块主要分布在main/audio目录",
        18,
        "语音处理模块主要分布在main/audio目录，核心由AudioCodec、AudioProcessor、WakeWord、OpusEncoderWrapper、OpusDecoderWrapper和AudioService协同完成。实时语音处理资料中对唤醒、信号处理、编解码和播放链路的划分，为本文理解这些模块关系提供了参照。设备端的任务不是完成完整语义理解，而是稳定地把本地声音转换为可传输的音频流，并把云端返回的音频及时播放出来。",
    ),
    (
        "本文所说的“智能大脑模块”主要指",
        12,
        "本文所说的“智能大脑模块”主要指设备端对云端会话的编排，而不是在ESP32-S3本地运行大语言模型。深度学习语音识别资料说明，完整ASR链路包含声学模型、语言模型和解码等复杂环节，因此本文将ASR放在云端服务侧更符合当前硬件边界。相关逻辑集中在Application和Protocol交互中：设备负责发送唤醒、监听、停止监听、中止播报和MCP等消息，云端负责ASR、LLM和TTS能力。",
    ),
    (
        "视觉反馈模块主要由main/display目录中的Display",
        17,
        "视觉反馈模块主要由main/display目录中的Display、LvglDisplay、EmoteDisplay等抽象支撑，esp_vocat板级资源则提供360×360圆屏布局、表情文件和自定义页面。LVGL文档为嵌入式图形界面、主题和控件组织提供了实现依据，本课题则把这些能力收束到圆屏状态反馈上。该模块的作用不是简单显示文字，而是在唤醒、监听、播报、底座动作和定时器页面之间提供可见状态。",
    ),
]

for prefix, orig, text in later_targets:
    found = False
    for p in doc.paragraphs:
        if p.text.strip().startswith(prefix):
            set_text_with_cite(p, text, orig)
            found = True
            break
    if not found:
        print("WARN target not found", prefix)

ref_title_idx = next(i for i, p in enumerate(doc.paragraphs) if p.text.strip() == "参考文献")
ref_paras = []
for p in doc.paragraphs[ref_title_idx + 1 :]:
    if p.style.name.startswith("参考文献") and re.match(r"^\[\d+\]", p.text.strip()):
        ref_paras.append(p)
    elif ref_paras and p.text.strip() and not p.style.name.startswith("参考文献"):
        break
if len(ref_paras) != 20:
    print("WARN ref_paras", len(ref_paras))
for idx, (p, orig) in enumerate(zip(ref_paras, order), 1):
    st = p.style
    clear_para(p)
    p.style = st
    r = p.add_run(f"[{idx}] {old_refs[orig]}")
    r.font.color.rgb = RGBColor(0, 0, 0)

for p in doc.paragraphs:
    for r in p.runs:
        r.font.color.rgb = RGBColor(0, 0, 0)
for table in doc.tables:
    for row in table.rows:
        for cell in row.cells:
            for p in cell.paragraphs:
                for r in p.runs:
                    r.font.color.rgb = RGBColor(0, 0, 0)

doc.save(path)
print("saved", path.name, path.stat().st_size, "zip", zipfile.is_zipfile(path))
print("new_order", order)
