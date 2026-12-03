#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SDL3_mixer/SDL_mixer.h>

#include "Graphics.hpp"
#include "Handles.hpp"
#include "RenderingTypes.hpp"
#include "Widget.hpp"
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

inline constexpr int VIDEO_AUDIO_CHANNELS = 2;

namespace Sexy {
// FFmpeg frees through a pointer to the pointer.
struct VideoHandleDeleter {
  void operator()(AVFormatContext *theHandle) const {
    avformat_close_input(&theHandle);
  }
  void operator()(AVCodecContext *theHandle) const {
    avcodec_free_context(&theHandle);
  }
  void operator()(AVFrame *theHandle) const {
    av_frame_free(&theHandle);
  }
  void operator()(SwrContext *theHandle) const {
    swr_free(&theHandle);
  }
  void operator()(SwsContext *theHandle) const {
    sws_freeContext(theHandle);
  }
};
template <typename T>
using VideoHandle = std::unique_ptr<T, VideoHandleDeleter>;

class SexyAppBase;

class VideoWidget : public Widget {

public:
  SexyAppBase *mApp;

  explicit VideoWidget(SexyAppBase *theApp);
  ~VideoWidget() override;

  void Play();
  bool Playing() const;
  bool IsFinished() const;

  void LoadVideo(const std::string &thePath);
  void Draw(Graphics *g) override;
  void Update() override;

  double GetAudioClock() const;

  double GetFrameTime();

private:
  void LoadAudio();
  void QueueAudioFrame();

  TextureHandle mVideoTexture = NO_TEXTURE;

  bool mFinished = false;
  bool mVideoStartedRendering = false;
  int mVidStreamIndex = -1;
  int mVidWidth = 0;
  int mVidHeight = 0;
  VideoHandle<AVFormatContext> mFormatContext;
  const AVCodec *mVideoCodec = nullptr;
  VideoHandle<AVCodecContext> mVideoDecoder;
  AVPacket mPacket{};
  VideoHandle<AVFrame> mVideoFrame;
  VideoHandle<AVFrame> mAudioFrame;
  VideoHandle<SwsContext> mSwSContext;

  VideoHandle<AVCodecContext> mAudioDecoder;
  const AVCodec *mAudioCodec = nullptr;
  int mAudioStreamIndex = -1;
  VideoHandle<SwrContext> mSwrContext;
  AudioStreamHandle mVidAudioStream;
  MixerTrackHandle mVidAudioTrack;
  int mAudioChannels = VIDEO_AUDIO_CHANNELS;
  std::optional<uint64_t> mPlayStartTick;
  std::vector<uint8_t> mRGBABuffer;
};
} // namespace Sexy
