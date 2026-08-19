#pragma once

#include "link/LinkAlgorithm.h"

#include <memory>
#include <string>

std::unique_ptr<LinkAlgorithm> createLinkAlgorithm(const std::string& algorithmId);
bool isKnownAlgorithmId(const std::string& algorithmId);
