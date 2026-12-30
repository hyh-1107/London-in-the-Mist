#pragma once
#include "CoreMinimal.h"

// Keep platform shipping logging disabled. A scripted SurveyTest may request a
// bounded, game-thread-only list of semantic events. Flush after the measured run.
namespace ThamesEvents96
{
    bool Active();
    void Append(FString&& Line);
}
#define THAMES_EVENT96(Level, ...) \
    do { \
        UE_LOG(LogTemp,Level,__VA_ARGS__); \
        if (ThamesEvents96::Active()) { ThamesEvents96::Append(FString::Printf(__VA_ARGS__)); } \
    } while (false)
