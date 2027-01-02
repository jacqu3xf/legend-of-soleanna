#pragma once

void InstallCrashReport();
void OpenLogFile();

// Loading that takes forever gets reported too.
void WatchLoading(bool isLoading);
void WatchLoadingProgress();
