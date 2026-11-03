#pragma once

namespace sfm::algorithm
{
    class ISparseReconstruction
    {
    public:
        virtual ~ISparseReconstruction() = default;
        virtual void Reconstruct() = 0;
    };
}
