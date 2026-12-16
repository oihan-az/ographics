#ifndef OMEGA_GRAPHICS_ASSET_BUDGET_DEFERRED_HPP
#define OMEGA_GRAPHICS_ASSET_BUDGET_DEFERRED_HPP

#include <stdexcept>

namespace omega::asset_detail
{

class BudgetDeferred : public std::runtime_error
{
  public:
    using std::runtime_error::runtime_error;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_BUDGET_DEFERRED_HPP
