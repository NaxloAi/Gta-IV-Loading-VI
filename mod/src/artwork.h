#pragma once
#include <string>
#include <vector>

// Every PNG/JPG dropped into GtaIVLoadingVIData/artwork becomes a loading card.
// No rebuild is needed for later batches of artwork.
std::vector<std::wstring> scanArtwork(const std::wstring& dir);
std::string utf8(const std::wstring& text);
