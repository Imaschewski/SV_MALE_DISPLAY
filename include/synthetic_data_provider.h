#pragma once

#include "app_types.h"

namespace svmale
{
    class SyntheticDataProvider
    {
    public:
        bool update(uint64_t elapsed_ms, AppModel &model);

    private:
        uint64_t last_sample_ = UINT64_MAX;
    };
}