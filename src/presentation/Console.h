#pragma once

#include <span>

namespace mecanica360 {

class IServiceOrderService;

void printUsage();
int runConsole(IServiceOrderService& service, std::span<char* const> args);

}  // namespace mecanica360
