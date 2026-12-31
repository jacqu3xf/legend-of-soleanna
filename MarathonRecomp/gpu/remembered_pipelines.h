#pragma once

#include "pipeline.h"

#include <functional>

// The built-in list of pipelines to prepare at startup was made with the original game. Mods need more,
// and preparing one during play makes the game stutter. Keep those in a file and prepare them at the
// next start.

// Called when a pipeline had to be prepared during play. The time is only for the log.
void RememberPipeline(const PipelineState& pipelineState, double milliseconds);

// Passes on every pipeline from "pipelines.bin", which comes with the game, and "pipelines_learned.bin",
// which has the ones from earlier sessions.
void LoadRememberedPipelines(const std::function<void(const PipelineState&)>& prepare);
