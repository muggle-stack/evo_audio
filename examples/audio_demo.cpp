/**
 * EvoAudio Demo - 录音、播放示例
 *
 * Usage:
 *   ./audio_demo -l              # 列出设备
 *   ./audio_demo record 5 a.wav  # 录音 5 秒
 *   ./audio_demo play a.wav      # 播放文件
 */

#include "audio_api.hpp"
#include <iostream>
#include <fstream>
#include <chrono>
#include <thread>
#include <cstring>
#include <vector>
#include <atomic>
#include <csignal>
#include <string>

using EvoAudio::AudioCapture;
using EvoAudio::AudioPlayer;

static std::atomic<bool> g_running{true};

void signalHandler(int) {
    g_running = false;
}

void listDevices() {
    std::cout << "=== Input Devices ===" << std::endl;
    for (auto& [idx, name] : AudioCapture::ListDevices()) {
        std::cout << "  [" << idx << "] " << name << std::endl;
    }

    std::cout << "\n=== Output Devices ===" << std::endl;
    for (auto& [idx, name] : AudioPlayer::ListDevices()) {
        std::cout << "  [" << idx << "] " << name << std::endl;
    }
}

void writeWavHeader(std::ofstream& file, int sample_rate, int channels, int data_size) {
    int byte_rate = sample_rate * channels * 2;
    int block_align = channels * 2;
    int file_size = 36 + data_size;

    file.write("RIFF", 4);
    file.write(reinterpret_cast<char*>(&file_size), 4);
    file.write("WAVE", 4);
    file.write("fmt ", 4);
    int fmt_size = 16;
    file.write(reinterpret_cast<char*>(&fmt_size), 4);
    int16_t audio_format = 1;  // PCM
    file.write(reinterpret_cast<char*>(&audio_format), 2);
    int16_t ch = channels;
    file.write(reinterpret_cast<char*>(&ch), 2);
    file.write(reinterpret_cast<char*>(&sample_rate), 4);
    file.write(reinterpret_cast<char*>(&byte_rate), 4);
    int16_t ba = block_align;
    file.write(reinterpret_cast<char*>(&ba), 2);
    int16_t bps = 16;
    file.write(reinterpret_cast<char*>(&bps), 2);
    file.write("data", 4);
    file.write(reinterpret_cast<char*>(&data_size), 4);
}

void recordAudio(int seconds, const std::string& filename, int device = -1) {
    const int sample_rate = 48000;
    const int channels = 2;

    std::vector<uint8_t> all_data;

    AudioCapture capture(device);
    capture.SetCallback([&](const uint8_t* data, size_t size) {
        all_data.insert(all_data.end(), data, data + size);
    });

    std::cout << "Recording " << seconds << "s to " << filename << "..." << std::endl;

    if (!capture.Start(sample_rate, channels)) {
        std::cerr << "Failed to start capture" << std::endl;
        return;
    }

    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    capture.Stop();
    capture.Close();

    // Write WAV file
    std::ofstream file(filename, std::ios::binary);
    writeWavHeader(file, sample_rate, channels, all_data.size());
    file.write(reinterpret_cast<char*>(all_data.data()), all_data.size());
    file.close();

    std::cout << "Saved " << all_data.size() << " bytes" << std::endl;
}

void playAudio(const std::string& filename, int device = -1) {
    std::cout << "Playing " << filename << "..." << std::endl;

    AudioPlayer player(device);
    if (!player.PlayFile(filename)) {
        std::cerr << "Failed to play file" << std::endl;
    }

    std::cout << "Done" << std::endl;
}

void printUsage(const char* prog) {
    std::cout << "Usage:\n"
                << "  " << prog << " -l                    List devices\n"
                << "  " << prog << " record <secs> <file>  Record audio\n"
                << "  " << prog << " play <file>           Play audio\n";
}

int main(int argc, char* argv[]) {
    std::signal(SIGINT, signalHandler);

    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    if (std::strcmp(argv[1], "-l") == 0) {
        listDevices();
    } else if (std::strcmp(argv[1], "record") == 0 && argc >= 4) {
        int seconds = std::atoi(argv[2]);
        recordAudio(seconds, argv[3]);
    } else if (std::strcmp(argv[1], "play") == 0 && argc >= 3) {
        playAudio(argv[2]);
    } else {
        printUsage(argv[0]);
        return 1;
    }

    return 0;
}
