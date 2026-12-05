#include "VideoWidget.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <print>
#include <string>

#include <glad/glad.h>

#include "Color.hpp"
#include "Graphics.hpp"
#include "Rect.hpp"
#include "Renderer.hpp"
#include "RenderingTypes.hpp"
#include "SexyAppBase.hpp"
#include "SoundManager.hpp"

using namespace Sexy;

namespace {
constexpr int VIDEO_AUDIO_SAMPLE_RATE = 44100;
constexpr int VIDEO_AUDIO_TARGET_QUEUED_BYTES = VIDEO_AUDIO_SAMPLE_RATE * VIDEO_AUDIO_CHANNELS * sizeof(int16_t) / 4;
} // namespace

VideoWidget::VideoWidget(SexyAppBase *theApp)
    : mApp(theApp), mVideoFrame(av_frame_alloc()), mAudioFrame(av_frame_alloc()) {
}

VideoWidget::~VideoWidget() {
  av_packet_unref(&mPacket);

  if (mVideoTexture != 0u) {
    if (mApp && mApp->mRenderer) {
      glDeleteTextures(1, &mVideoTexture);
    }
  }
}

void VideoWidget::Play() {
  mPlayStartTick = SDL_GetTicks();
  if (mVidAudioTrack) {
    SDL_PropertiesID const aProps = SDL_CreateProperties();
    SDL_SetBooleanProperty(aProps, MIX_PROP_PLAY_HALT_WHEN_EXHAUSTED_BOOLEAN, false);
    MIX_PlayTrack(mVidAudioTrack.get(), aProps);
    SDL_DestroyProperties(aProps);
  }
}

bool VideoWidget::Playing() const {
  return mPlayStartTick.has_value();
}

bool VideoWidget::IsFinished() const {
  return mFinished;
}

void VideoWidget::LoadVideo(const std::string &thePath) {
  std::print("[SexyAppFramework] - Loading Video: {}\n", thePath);
  av_log_set_level(AV_LOG_ERROR);

  // Video
  AVFormatContext *aFormatContext = nullptr;
  if (avformat_open_input(&aFormatContext, thePath.c_str(), nullptr, nullptr) < 0 || !aFormatContext) {
    return;
  }
  mFormatContext.reset(aFormatContext);
  if (avformat_find_stream_info(mFormatContext.get(), nullptr) < 0) {
    return;
  }

  mVidStreamIndex = av_find_best_stream(mFormatContext.get(), AVMEDIA_TYPE_VIDEO, -1, -1, &mVideoCodec, 0);
  if (mVidStreamIndex < 0 || !mVideoCodec) {
    return;
  }

  mVideoDecoder.reset(avcodec_alloc_context3(mVideoCodec));
  if (!mVideoDecoder || !mVideoFrame) {
    return;
  }
  mVideoDecoder->thread_count = 0;
  if (avcodec_parameters_to_context(mVideoDecoder.get(), mFormatContext->streams[mVidStreamIndex]->codecpar) < 0 ||
      avcodec_open2(mVideoDecoder.get(), mVideoCodec, nullptr) < 0) {
    return;
  }

  AVCodecParameters const *aParameters = mFormatContext->streams[mVidStreamIndex]->codecpar;
  mVidWidth = aParameters->width;
  mVidHeight = aParameters->height;
  bool aGotFirstFrame = false;
  while (av_read_frame(mFormatContext.get(), &mPacket) >= 0) {
    if (mPacket.stream_index == mVidStreamIndex) {
      avcodec_send_packet(mVideoDecoder.get(), &mPacket);
      av_packet_unref(&mPacket);
      if (avcodec_receive_frame(mVideoDecoder.get(), mVideoFrame.get()) == 0) {
        aGotFirstFrame = true;
        break;
      }
    } else {
      av_packet_unref(&mPacket);
    }
  }
  if (!aGotFirstFrame || mVidWidth <= 0 || mVidHeight <= 0) {
    return;
  }

  mSwSContext.reset(sws_getContext(mVidWidth, mVidHeight, static_cast<AVPixelFormat>(mVideoFrame->format), mVidWidth, mVidHeight,
                                   AV_PIX_FMT_RGB0, SWS_BILINEAR, nullptr, nullptr, nullptr));
  mRGBABuffer.resize(static_cast<size_t>(mVidWidth) * static_cast<size_t>(mVidHeight) * 4);

  glGenTextures(1, &mVideoTexture);
  glBindTexture(GL_TEXTURE_2D, mVideoTexture);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, mVidWidth, mVidHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  LoadAudio();

  av_seek_frame(mFormatContext.get(), -1, 0, AVSEEK_FLAG_BACKWARD);
  avcodec_flush_buffers(mVideoDecoder.get());
  if (mAudioDecoder) {
    avcodec_flush_buffers(mAudioDecoder.get());
  }
}

void VideoWidget::LoadAudio() {
  mAudioStreamIndex = av_find_best_stream(mFormatContext.get(), AVMEDIA_TYPE_AUDIO, -1, -1, &mAudioCodec, 0);
  if (mAudioStreamIndex < 0 || !mAudioCodec || !mAudioFrame) {
    return;
  }

  mAudioDecoder.reset(avcodec_alloc_context3(mAudioCodec));
  if (!mAudioDecoder ||
      avcodec_parameters_to_context(mAudioDecoder.get(), mFormatContext->streams[mAudioStreamIndex]->codecpar) < 0 ||
      avcodec_open2(mAudioDecoder.get(), mAudioCodec, nullptr) < 0 ||
      mAudioDecoder->sample_rate <= 0) {
    mAudioDecoder.reset();
    return;
  }

  const AVChannelLayout anOutLayout = AV_CHANNEL_LAYOUT_STEREO;
  const AVChannelLayout &anInLayout = mAudioDecoder->ch_layout;
  mAudioChannels = VIDEO_AUDIO_CHANNELS;

  SwrContext *aResampler = nullptr;
  const int aResult = swr_alloc_set_opts2(&aResampler, &anOutLayout, AV_SAMPLE_FMT_S16, VIDEO_AUDIO_SAMPLE_RATE,
                                          &anInLayout, mAudioDecoder->sample_fmt, mAudioDecoder->sample_rate, 0, nullptr);
  mSwrContext.reset(aResampler);
  if (aResult < 0 || !mSwrContext || swr_init(mSwrContext.get()) < 0) {
    mAudioDecoder.reset();
    return;
  }

  SDL_AudioSpec aSpec{};
  aSpec.format = SDL_AUDIO_S16;
  aSpec.channels = mAudioChannels;
  aSpec.freq = VIDEO_AUDIO_SAMPLE_RATE;
  mVidAudioStream.reset(SDL_CreateAudioStream(&aSpec, &aSpec));
  if (!mVidAudioStream) {
    mAudioDecoder.reset();
    return;
  }

  const SoundManager *aSoundManager = mApp ? mApp->mSoundManager.get() : nullptr;
  if (aSoundManager && aSoundManager->GetMixer()) {
    mVidAudioTrack.reset(MIX_CreateTrack(aSoundManager->GetMixer()));
    if (mVidAudioTrack) {
      MIX_SetTrackAudioStream(mVidAudioTrack.get(), mVidAudioStream.get());
    }
  }

  for (int i = 0; i < 4; ++i) {
    while (av_read_frame(mFormatContext.get(), &mPacket) >= 0) {
      const bool aIsAudio = mPacket.stream_index == mAudioStreamIndex;
      if (aIsAudio) {
        avcodec_send_packet(mAudioDecoder.get(), &mPacket);
      }
      av_packet_unref(&mPacket);
      if (aIsAudio && avcodec_receive_frame(mAudioDecoder.get(), mAudioFrame.get()) == 0) {
        QueueAudioFrame();
        break;
      }
    }
  }
}

void VideoWidget::QueueAudioFrame() {
  const int64_t aMaxOutSamples = av_rescale_rnd(
      swr_get_delay(mSwrContext.get(), mAudioDecoder->sample_rate) + mAudioFrame->nb_samples,
      VIDEO_AUDIO_SAMPLE_RATE, mAudioDecoder->sample_rate, AV_ROUND_UP);
  const int aBytesPerSample = mAudioChannels * static_cast<int>(sizeof(int16_t));
  if (aMaxOutSamples <= 0 || aMaxOutSamples > std::numeric_limits<int>::max() / aBytesPerSample) {
    return;
  }

  uint8_t *anOutput = nullptr;
  int aLineSize = 0;
  const auto aSampleCount = static_cast<int>(aMaxOutSamples);
  if (av_samples_alloc(&anOutput, &aLineSize, mAudioChannels, aSampleCount, AV_SAMPLE_FMT_S16, 0) < 0) {
    return;
  }
  const std::unique_ptr<uint8_t, decltype(&av_free)> anOutputOwner(anOutput, av_free);
  const int aNumSamples = swr_convert(mSwrContext.get(), &anOutput, aSampleCount,
                                      mAudioFrame->extended_data, mAudioFrame->nb_samples);
  if (aNumSamples > 0) {
    SDL_PutAudioStreamData(mVidAudioStream.get(), anOutput, aNumSamples * aBytesPerSample);
  }
}

void VideoWidget::Draw(Graphics *g) {
  if (mVideoTexture == NO_TEXTURE) {
    return;
  }
  if (mVideoStartedRendering) {
    g->mDestImage->BltRawTexture(mVideoTexture, mVidWidth, mVidHeight,
                                 Rect(static_cast<int>(g->mTransX), static_cast<int>(g->mTransY), mWidth, mHeight),
                                 Rect(0, 0, mVidWidth, mVidHeight), g->mClipRect, g->mColor, g->mDrawMode);
  } else {
    g->PushState();
    g->SetColor(Color(0, 0, 0));
    g->FillRect(0, 0, mWidth, mHeight);
    g->PopState();
  }
}

double VideoWidget::GetAudioClock() const {
  return mPlayStartTick ? (SDL_GetTicks() - *mPlayStartTick) / 1000.0 + 0.1 : 0.0;
}

double VideoWidget::GetFrameTime() {
  AVStream const *aStream = mFormatContext->streams[mVidStreamIndex];
  int64_t const aPts = mVideoFrame->best_effort_timestamp;
  double const aTime = (aPts * av_q2d(aStream->time_base));
  return aTime;
}

void VideoWidget::Update() {
  if (mVideoTexture == NO_TEXTURE || !mPlayStartTick) {
    return;
  }

  if (mVidAudioTrack && !MIX_TrackPlaying(mVidAudioTrack.get())) {
    SDL_PropertiesID const aProps = SDL_CreateProperties();
    SDL_SetBooleanProperty(aProps, MIX_PROP_PLAY_HALT_WHEN_EXHAUSTED_BOOLEAN, false);
    MIX_PlayTrack(mVidAudioTrack.get(), aProps);
    SDL_DestroyProperties(aProps);
  }

  bool aNeedsAudio = mVidAudioStream && SDL_GetAudioStreamQueued(mVidAudioStream.get()) < VIDEO_AUDIO_TARGET_QUEUED_BYTES;
  double aAudioClock = GetAudioClock();
  bool aNeedsVideo = GetFrameTime() <= aAudioClock;

  while ((aNeedsVideo || aNeedsAudio) && av_read_frame(mFormatContext.get(), &mPacket) >= 0) {
    aAudioClock = GetAudioClock();

    if (mPacket.stream_index == mVidStreamIndex) {
      avcodec_send_packet(mVideoDecoder.get(), &mPacket);
      if (avcodec_receive_frame(mVideoDecoder.get(), mVideoFrame.get()) == 0) {
        if (mSwSContext && (mVideoTexture != 0u) &&
            mVideoFrame->width > 0 && mVideoFrame->height > 0 &&
            mVideoFrame->width <= mVidWidth && mVideoFrame->height <= mVidHeight) {
          size_t const aRequiredSize =
              static_cast<size_t>(mVideoFrame->width) * static_cast<size_t>(mVideoFrame->height) * 4;
          if (mRGBABuffer.size() < aRequiredSize) {
            mRGBABuffer.resize(aRequiredSize);
          }
          uint8_t *aData = mRGBABuffer.data();
          std::array<uint8_t *, 4> aDest = {aData, nullptr, nullptr, nullptr};
          std::array<int, 4> aDestLineSize = {mVideoFrame->width * 4, 0, 0, 0};
          sws_scale(mSwSContext.get(), mVideoFrame->data, mVideoFrame->linesize, 0, mVideoFrame->height, aDest.data(),
                    aDestLineSize.data());

          glBindTexture(GL_TEXTURE_2D, mVideoTexture);
          glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, mVideoFrame->width, mVideoFrame->height, GL_RGBA,
                          GL_UNSIGNED_BYTE, aData);
        }

        mVideoStartedRendering = true;
        aNeedsVideo = GetFrameTime() <= aAudioClock;
      }
    } else if (mAudioDecoder && mPacket.stream_index == mAudioStreamIndex) {
      avcodec_send_packet(mAudioDecoder.get(), &mPacket);
      while (avcodec_receive_frame(mAudioDecoder.get(), mAudioFrame.get()) == 0) {
        QueueAudioFrame();

        aNeedsAudio =
            mVidAudioStream && SDL_GetAudioStreamQueued(mVidAudioStream.get()) < VIDEO_AUDIO_TARGET_QUEUED_BYTES;
      }
    }

    av_packet_unref(&mPacket);
  }
  if (aNeedsVideo || aNeedsAudio) {
    mFinished = true;
  }
}
