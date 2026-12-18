#ifndef OMEGA_SAMPLE_STATISTICS_HLSLI
#define OMEGA_SAMPLE_STATISTICS_HLSLI

struct SampleStatistics3
{
    float3 mean;
    float3 m2;
    uint count;
};

void add_sample(inout SampleStatistics3 statistics, float3 value)
{
    statistics.count++;

    const float3 delta = value - statistics.mean;

    statistics.mean += delta / float(statistics.count);
    statistics.m2 += delta * (value - statistics.mean);
}

float3 sample_variance(SampleStatistics3 statistics)
{
    return max(0.0f, statistics.m2 / float(max(statistics.count, 1u)));
}

float3 sample_standard_deviation(SampleStatistics3 statistics)
{
    return sqrt(sample_variance(statistics));
}

#endif // OMEGA_SAMPLE_STATISTICS_HLSLI