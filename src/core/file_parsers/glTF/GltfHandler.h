#pragma once

#include <vector>
#include <variant>
#include <type_traits>

#include "core/Types/Types.h"
#include "core/file_parsers/JSON/JsonParser.h"

namespace patronus::file_parser
{

  //  glTF 2.0 reference: https://www.khronos.org/assets/uploads/developers/presentations/gltf20-reference-guide.pdf
  //
  //  glTF core data types (see JSON) and where they occur:
  //  - Objects) 
  //    - Root value.
  //    - Scenes and nodes)
  //      - Scene objects within "scenes" array.
  //      - Node  objects within "nodes"  array.
  //
  //  - Arrays)
  //    - Scenes and nodes)
  //      - "scenes" array within root value.
  //      - "nodes"  array within root value.
  //      - "nodes"  array within scene objects.
  //      - "children", "matrix", "translation", "rotation" and "scale" arrays within node objects.
  //
  //  - Integers)
  //    - Scenes and nodes)
  //      - Values within "matrix", "translation", "rotation" and "scale" arrays of node objects 
  //        can occur as integers but have to be converted to floats! 
  //      - "scene" within the root value. 
  //      - Node indices within "nodes" array within scene objects.
  //      - Node indices within "children" array within node objects.
  //      - Mesh index and camera index within node objects.
  //
  //  - Numbers)
  //    - Scenes and nodes)
  //      - Values within "matrix", "translation", "rotation" and "scale" arrays of node objects.

  //  Our implementation choices:
  //  - Unknown key:      skip
  //  - Wrong root value: error
  //  - Wrong type:       error

  namespace gltf
  {

    inline constexpr uint32 kInvalidIndex{std::numeric_limits<uint32>::max()};

    // Protect against wrong index usage. 
    // For example when trying to use a scene index for a node.
    template <typename Tag>
    struct Index
    {
      uint32 value{kInvalidIndex};

      constexpr bool IsValid() const { return value != kInvalidIndex; }

      constexpr Index() = default;

      template <typename T>
      explicit constexpr Index(T v) noexcept 
      { 
        static_assert(std::is_integral_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>, "T must be an arithmetic type"); 
        value = static_cast<uint32>(v); 
      }

      explicit constexpr operator uint32() const noexcept { return value; } // Index -> uint32 (and expands to every other integral type indirectly).
      friend constexpr bool operator==(Index, Index) noexcept = default;
    };

    using NodeIndex   = Index<struct NodeTag>;
    using MeshIndex   = Index<struct MeshTag>;
    using CameraIndex = Index<struct CameraTag>;
    using SceneIndex  = Index<struct SceneTag>;

    struct Node
    {
      float                  translation[3] = {0.f, 0.f, 0.f};
      float                  quaternion[4]  = {0.f, 0.f, 0.f, 1.f};
      float                  scale[3]       = {1.f, 1.f, 1.f};
      float                  matrix[16]     = {1.f, 0.f, 0.f, 0.f,   0.f, 1.f, 0.f, 0.f,   0.f, 0.f, 1.f, 0.f,   0.f, 0.f, 0.f, 1.f};
      MeshIndex              mesh{};
      CameraIndex            camera{};
      std::vector<NodeIndex> children;
    };

    struct Scene
    {
      std::vector<NodeIndex> nodes;
    };

    struct Document
    {
      // Scenes and nodes.
      SceneIndex         scene{};
      std::vector<Scene> scenes;
      std::vector<Node>  nodes;
    };

    // Force that the value of the variant are variables of the corresponding structure.
    template <typename Owner, typename... Members>
    struct Binding
    {
      StringView                     key{};
      std::variant<Members Owner::*...> member{};
    };

    using NodeBinding     = Binding<Node, float[3], float[4], float[16], MeshIndex, CameraIndex, std::vector<NodeIndex>>;
    using SceneBinding    = Binding<Scene, std::vector<NodeIndex>>;
    using DocumentBinding = Binding<Document, SceneIndex, std::vector<Scene>, std::vector<Node>>;

    inline constexpr NodeBinding kNodeKeys[] = {
      { "translation", &Node::translation },
      { "rotation",    &Node::quaternion },
      { "scale",       &Node::scale },
      { "matrix",      &Node::matrix },
      { "mesh",        &Node::mesh },
      { "camera",      &Node::camera },
      { "children",    &Node::children }
    };

    inline constexpr SceneBinding kSceneKeys[] = {
      { "nodes", &Scene::nodes }
    };

    inline constexpr DocumentBinding kDocumentKeys[] = {
      { "scene",  &Document::scene },
      { "scenes", &Document::scenes },
      { "nodes",  &Document::nodes }
    };

    // Context is the current object {} of array [] the data is from.
    using Context = std::variant<Document*, Scene*, Node*, std::vector<Scene>*, std::vector<Node>*, std::vector<NodeIndex>*, float (*)[3], float (*)[4], float (*)[16]>;
    
    // Data within the context, in other words the data types the class will write too.
    using UnknownKey = std::monostate;
    using Target     = std::variant<UnknownKey, SceneIndex*, std::vector<Scene>*, std::vector<Node>*, std::vector<NodeIndex>*, float (*)[3], float (*)[4], float (*)[16], MeshIndex*, CameraIndex*>;

    template <typename Owner, typename Keys>
    Target Resolve(Owner& owner, const Keys& keys, StringView key)
    {
      for (const auto& binding : keys)
      {
        if (binding.key == key)
          return std::visit([&owner](auto member) -> Target { return &(owner.*member); }, binding.member);
      }

      return UnknownKey{};
    }

  } // namespace gltf

  struct Gltf2ParseResult
  {
    const JsonParseResult json_result{};
    const gltf::Document  gltf_result;
  };

  class Gltf2Handler
  {
  public:
    bool OnObjectBegin() noexcept;
    bool OnObjectEnd() noexcept           { return Close(); }
    bool OnArrayBegin() noexcept;
    bool OnArrayEnd() noexcept            { index_.pop_back(); return Close(); }
    bool OnKey(StringView key) noexcept;
    bool OnString(StringView) noexcept    { return !context_.empty(); }
    bool OnInteger(int64 value) noexcept;
    bool OnNumber(double value) noexcept;
    bool OnBool(bool) noexcept            { return !context_.empty(); }
    bool OnNull() noexcept                { return !context_.empty(); }

    const gltf::Document& GetDocument() const noexcept { return doc_; }

  private:
    uint8                      skip_depth_{};
    gltf::Document             doc_{};
    gltf::Target               target_{gltf::UnknownKey{}};
    std::vector<usize>         index_;
    std::vector<gltf::Context> context_;

    bool Close() noexcept;
  };

  inline Gltf2ParseResult ParseGltf2(std::span<char> gltf_file)
  {
    Gltf2Handler gltf_handler;
    JsonParseResult result = ParseJson(gltf_file, gltf_handler);
    return { .json_result = result, .gltf_result = gltf_handler.GetDocument() };
  }
  
} // namespace patronus::file_parser