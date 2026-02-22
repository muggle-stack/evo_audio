# Audio - 实时音频 I/O 库

跨平台音频采集、播放与重采样库，基于 PortAudio，提供 C++ 和 Python 接口。

## 特性

- 音频采集（`AudioCapture`）和播放（`AudioPlayer`），回调驱动
- 全双工音频 I/O（`AudioDuplex`），输入输出时间同步，专为 AEC 设计
- 内置采样率转换（`Resampler`），支持线性插值和 libsamplerate 高质量模式
- Python 绑定（pybind11），支持上下文管理器
- RISC-V 向量化（RVV）优化重采样路径

## 依赖

### 系统依赖

| 平台 | 安装命令 |
|------|---------|
| Ubuntu/Debian | `sudo apt install libportaudio-dev libsndfile1-dev` |
| macOS | `brew install portaudio libsndfile` |

可选依赖：`libsamplerate`（高质量重采样）、`pybind11`（Python 绑定）

## 编译

```bash
mkdir -p build && cd build
cmake .. && make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu)
```

CMake 选项：

| 选项 | 默认 | 说明 |
|------|------|------|
| `AUDIO_BUILD_PYTHON` | ON | 构建 Python 绑定 |
| `AUDIO_BUILD_EXAMPLES` | ON | 构建示例程序 |
| `AUDIO_SHARED` | OFF | 构建共享库 |

编译产物：

```
build/lib/libevo_audio.a       # 音频 I/O 静态库
build/lib/libaudio_resampler.a   # 重采样静态库
build/bin/audio_demo             # C++ 示例
```

## 快速开始

### C++

```cpp
#include "audio_api.hpp"

int main() {
    EvoAudio::AudioCapture capture;
    capture.SetCallback([](const uint8_t* data, size_t size) {
        // 处理 PCM16 音频数据
    });
    capture.Start(16000, 1, 3200);  // 16kHz, 单声道
    std::this_thread::sleep_for(std::chrono::seconds(5));
    capture.Stop();
    return 0;
}
```

### Python

```bash
cd modules/audio/python && pip install -e .
```

```python
import evo_audio
from evo_audio import AudioCapture

with AudioCapture() as cap:
    cap.set_callback(lambda data: print(f"收到 {len(data)} 字节"))
    cap.start(sample_rate=16000, channels=1)
    import time; time.sleep(5)
```

## 示例

```bash
# C++
./build/bin/audio_demo -l              # 列出音频设备
./build/bin/audio_demo record 5 a.wav  # 录音 5 秒
./build/bin/audio_demo play a.wav      # 播放 WAV 文件

# Python
python tests/test_audio.py -l          # 列出设备
python tests/test_audio.py -r 5        # 录音 5 秒
python tests/test_audio.py -p a.wav    # 播放文件
```

## API 概览

### 核心类（命名空间 `EvoAudio::`）

| 类 | 说明 |
|----|------|
| `AudioCapture` | 音频采集，回调模式，PCM16 输出 |
| `AudioPlayer` | 音频播放，支持 PCM 写入和 WAV 文件播放 |
| `AudioDuplex` | 全双工 I/O，Float32 格式，48kHz，适用于 AEC |
| `Resampler` | 采样率转换，支持流式处理 |

### 全局函数

| 函数 | 说明 |
|------|------|
| `Init(config)` | 初始化全局音频配置 |
| `GetConfig()` | 获取当前全局配置 |

详细文档见 [API.md](API.md)

## 配置参数

### AudioConfig

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| `sample_rate` | `int` | `16000` | 采样率 (Hz) |
| `channels` | `int` | `1` | 声道数 |
| `chunk_size` | `int` | `3200` | 每次回调字节数 |
| `capture_device` | `int` | `-1` | 录音设备索引（-1 = 默认） |
| `player_device` | `int` | `-1` | 播放设备索引（-1 = 默认） |

### Resampler::Config

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| `input_sample_rate` | `int` | `16000` | 输入采样率 |
| `output_sample_rate` | `int` | `48000` | 输出采样率 |
| `channels` | `int` | `1` | 声道数 |
| `method` | `ResampleMethod` | `LINEAR_UPSAMPLE` | 重采样算法 |

## CMake 集成

```cmake
add_subdirectory(modules/audio)
target_link_libraries(your_target PRIVATE evo_audio audio_resampler)
```

## 许可证

MIT License - 详见 [LICENSE](LICENSE)
