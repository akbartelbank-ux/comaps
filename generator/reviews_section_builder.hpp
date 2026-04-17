#pragma once

#include <string>

namespace generator
{
/*!
 * @param reviewsPath a path to reviews JSON file output by the reviews preprocessing tool
 * @param mwmFile a path to the MWM file being updated
 */
void BuildReviewsSection(std::string const & reviewsPath, std::string const & mwmFile);
}  // namespace generator
