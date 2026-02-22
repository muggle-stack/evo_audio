"""
EvoAudio - 音频采集和播放库
"""

from ._evo_audio import AudioCapture, AudioPlayer, init, get_config

__all__ = ['AudioCapture', 'AudioPlayer', 'init', 'get_config']
__version__ = '1.0.0'
