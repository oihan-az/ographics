#ifndef OGFX_QUERY_COMMANDS_HPP
#define OGFX_QUERY_COMMANDS_HPP

#include <ogfx/pipeline_stage.hpp>

#include <cstdint>

namespace ogfx
{

class QueryPool;

struct QueryPoolResetInfo
{
    const QueryPool* query_pool = nullptr;

    uint32_t first_query = 0;
    uint32_t query_count = 0;
};

struct TimestampWriteInfo
{
    const QueryPool* query_pool = nullptr;

    uint32_t query = 0;

    PipelineStage stage = PipelineStage::BottomOfPipe;
};

} // namespace ogfx

#endif // OGFX_QUERY_COMMANDS_HPP
