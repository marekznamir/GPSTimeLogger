#include "Display/Screens/IScreen.hpp"
#include "Display/Screens/MainScreen.hpp"

namespace Display
{

template <typename T>
void IScreen<T>::draw()
{
    static_cast<T*>(this)->draw();
}

template class IScreen<MainScreen>;

} // namespace Display
