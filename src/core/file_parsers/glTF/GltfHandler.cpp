#include "GltfHandler.h"

namespace patronus::file_parser
{

  bool Gltf2Handler::OnObjectBegin() noexcept
  { 
    // glTF file's root value should always be an object.
    if (context_.size() == 0)
    {
      context_.push_back(&doc_);
      return true;
    }

    // If an object within an array ends with an unknown key the target is not reset by a key since elements within arrays don't require keys.
    // To solve this check if we are within an array objects so the context can be reset and eventually the target by a known key.
    bool within_object_array = std::holds_alternative<std::vector<gltf::Node>*>(context_.back()) || std::holds_alternative<std::vector<gltf::Scene>*>(context_.back());
    if (skip_depth_ > 0 || (!within_object_array && std::holds_alternative<gltf::UnknownKey>(target_)))
    {
      ++skip_depth_;
      return true;
    }

    // Objects always appear (except root value) in arrays which require no keys and are always of one type,
    // causing the context to determine the next step (not the target).
    gltf::Context top = context_.back();
    if      (auto* nodes  = std::get_if<std::vector<gltf::Node>*>(&top))  { context_.push_back(&(*nodes)->emplace_back());  }
    else if (auto* scenes = std::get_if<std::vector<gltf::Scene>*>(&top)) { context_.push_back(&(*scenes)->emplace_back()); }
    else    return false;

    return true;
  }

  bool Gltf2Handler::OnArrayBegin() noexcept
  { 
    // glTF file's root value should always be an object.
    if (context_.size() == 0)
      return false;

    // New index required for the new array.
    index_.emplace_back();

    if (skip_depth_ > 0 || std::holds_alternative<gltf::UnknownKey>(target_))
    {
      ++skip_depth_;
      return true;
    }

    if      (auto* nodes        = std::get_if<std::vector<gltf::Node>*>(&target_))      { context_.push_back(*nodes);        }
    else if (auto* array3       = std::get_if<float (*)[3]>(&target_))                  { context_.push_back(*array3);       } 
    else if (auto* array4       = std::get_if<float (*)[4]>(&target_))                  { context_.push_back(*array4);       } 
    else if (auto* array16      = std::get_if<float (*)[16]>(&target_))                 { context_.push_back(*array16);      } 
    else if (auto* node_indices = std::get_if<std::vector<gltf::NodeIndex>*>(&target_)) { context_.push_back(*node_indices); }
    else if (auto* scenes       = std::get_if<std::vector<gltf::Scene>*>(&target_))     { context_.push_back(*scenes);       }
    else    return false;

    return true;
  }

  bool Gltf2Handler::OnKey(StringView key) noexcept
  {
    if (skip_depth_ > 0)
      return true;

    // glTF allows multiple usages of the same key, key is context dependend.
    gltf::Context top = context_.back();
    if      (auto* node  = std::get_if<gltf::Node*>(&top))     target_ = gltf::Resolve(**node,  gltf::kNodeKeys,     key);
    else if (auto* scene = std::get_if<gltf::Scene*>(&top))    target_ = gltf::Resolve(**scene, gltf::kSceneKeys,    key);
    else if (auto* doc   = std::get_if<gltf::Document*>(&top)) target_ = gltf::Resolve(**doc,   gltf::kDocumentKeys, key);
    else    return false;

    return true;
  }

  bool Gltf2Handler::OnInteger(int64 value) noexcept
  {
    // glTF file's root value should always be an object.
    if (context_.size() == 0)
      return false;

    if (skip_depth_ > 0 || std::holds_alternative<gltf::UnknownKey>(target_))
      return true;

    if      (auto* array        = std::get_if<float (*)[3]>(&target_))                  { (**array)[index_.back()]      = static_cast<float>(value); ++index_.back(); } 
    else if (auto* quaternion   = std::get_if<float (*)[4]>(&target_))                  { (**quaternion)[index_.back()] = static_cast<float>(value); ++index_.back(); }
    else if (auto* matrix       = std::get_if<float (*)[16]>(&target_))                 { (**matrix)[index_.back()]     = static_cast<float>(value); ++index_.back(); }
    else if (auto* node_indices = std::get_if<std::vector<gltf::NodeIndex>*>(&target_)) { (*node_indices)->push_back(static_cast<gltf::NodeIndex>(value));            }
    else if (auto* mesh_index   = std::get_if<gltf::MeshIndex*>(&target_))              { **mesh_index                  = static_cast<gltf::MeshIndex>(value);        }
    else if (auto* cam_index    = std::get_if<gltf::CameraIndex*>(&target_))            { **cam_index                   = static_cast<gltf::CameraIndex>(value);      }
    else if (auto* scene_index  = std::get_if<gltf::SceneIndex*>(&target_))             { **scene_index                 = static_cast<gltf::SceneIndex>(value);       }
    else    return false;
    
    return true;
  }

  bool Gltf2Handler::OnNumber(double value) noexcept
  {
    // glTF file's root value should always be an object.
    if (context_.size() == 0)
      return false;

    if (skip_depth_ > 0 || std::holds_alternative<gltf::UnknownKey>(target_))
      return true;

    if      (auto* array      = std::get_if<float (*)[3]>(&target_))  { (**array)[index_.back()]      = static_cast<float>(value); ++index_.back(); } 
    else if (auto* quaternion = std::get_if<float (*)[4]>(&target_))  { (**quaternion)[index_.back()] = static_cast<float>(value); ++index_.back(); }
    else if (auto* matrix     = std::get_if<float (*)[16]>(&target_)) { (**matrix)[index_.back()]     = static_cast<float>(value); ++index_.back(); }
    else    return false;

    return true;
  }

  bool Gltf2Handler::Close() noexcept
  {
    if (skip_depth_ > 0)
      --skip_depth_;
    else
      context_.pop_back();

    return true;
  }

} // namespace patronus::file_parser