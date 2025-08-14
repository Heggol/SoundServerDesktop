#pragma once

#include <string>

namespace SoundServer
{
struct AudioDevice
{
    ma_device_id id;
    std::string name;
    bool isDefault = false;
};
}  // namespace SoundServer