#pragma once

#include <sfm/data/Landmark.h>
#include <sfm/project/Project.h>

namespace sfm::algorithm
{
    /// Retriangulates a landmark using all of its observations across multiple views.
    /// Uses SVD-based linear triangulation (DLT method) for robust multi-point triangulation.
    ///
    /// @param lm The landmark to retriangulate (will update xyz coordinates and reconstructed flag)
    /// @param project The project containing camera calibrations and view poses
    void retriangulateLandmark(sfm::data::Landmark& lm, sfm::project::Project& project);
}