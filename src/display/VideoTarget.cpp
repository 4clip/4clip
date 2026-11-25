#include "VideoTarget.h"

namespace fourclip {
namespace VideoTarget {

DisplayTarget toDisplayTarget(Value target, InputId input)
{
    switch (target) {
    case Preview: return {DisplayTarget::Kind::Preview, NoInput};
    case Program: return {DisplayTarget::Kind::Program, NoInput};
    case Input: return {DisplayTarget::Kind::Input, input};
    case Draft: return {DisplayTarget::Kind::Draft, NoInput};
    }
    return {};
}

} // namespace VideoTarget
} // namespace fourclip
