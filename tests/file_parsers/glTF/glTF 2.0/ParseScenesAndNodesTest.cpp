#include <cstdio>
#include <algorithm>
#include <array>
#include <span>
#include <ranges>

#include "core/Types/Types.h"
#include "core/file_parsers/JSON/JsonParser.h"
#include "core/file_parsers/glTF/GltfHandler.h"

using namespace patronus::file_parser;

namespace
{

  inline unsigned int failures{};

  void Check(bool condition, const char* what) 
  {
    if (condition)
      return;

    std::fprintf(stderr, "FAIL: %s\n", what);
    ++failures;
  }

  int TestFailed()
  {
    if (failures != 0) 
    {
      std::fprintf(stderr, "%d check(s) failed\n", failures);
      return 1;
    }

    return 0;
  }

} // namespace

int main()
{
  patronus::String glTF_correct = R"(

  {
    "scene": 0,
    "scenes": [
      {
        "nodes": [ 0, 1, 2 ]
      }
    ],
    "nodes": [
      {
        "name":     "Big Potato",
        "children": [ 3, 4 ]
      },
      {
        "translation": [ 1,   0.0, 0 ],
        "rotation":    [ 1.0, 0,   0, 1 ],
        "scale":       [ 2,   1,   1.0 ]
      },
      {
        "matrix": [
          1,   0,   0.0, 0,
          0,   1,   0,   0.0,
          0.0, 0,   1.0, 0,
          5,   6.0, 7,   1
        ]
      },
      {
        "name" : "Mesh example",
        "mesh":  4
      },
      {
        "camera": 2,
        "name" :  "Camera example"
      },
      {
        "name":     "Big Potato 2",
        "children": [ 4, 10 ],
        "matrix": [
          1,   0,   0.0, 0,
          0,   1,   0,   0.0,
          0.0, 0,   1.0, 0,
          6,   7.0, 8,   1
        ],
        "camera": 1,
        "mesh":   5
      }
    ]
  }
    
  )";

  patronus::String glTF_incorrect = R"(
  
  {
    "scene": 0,
    "scenes": [
      {
        "nodes": [ 0, 1.0, 2 ]
      }
    ],
    "nodes": [
      {
        "name":     "Big Potato",
        "children": [ 3.0, 4 ]
      },
      {
        "translation": [ 1,   0.0, 0 ],
        "rotation":    [ 1.0, 0,   0, 1 ],
        "scale":       [ 2,   1,   1.0 ]
      },
      {
        "matrix": [
          1,   0,   0.0, 0,
          0,   1,   0,   0.0,
          0.0, 0,   1.0, 0,
          5,   6.0, 7,   1
        ]
      },
      {
        "name" : "Mesh example",
        "mesh":  4
      },
      {
        "camera": 2,
        "name" :  "Camera example"
      },
      {
        "name":     "Big Potato 2",
        "children": [ 4, 10 ],
        "matrix": [
          1,   0,   0.0, 0,
          0,   1,   0,   0.0,
          0.0, 0,   1.0, 0,
          6,   7.0, 8,   1
        ],
        "camera": 1,
        "mesh":   5
      }
    ]
  }
    
  )";

  {
    Gltf2ParseResult result = ParseGltf2(std::span<char>(glTF_correct));
    Check(result.json_result.error == JsonError::kNone, "Error occured while parsing correct glTF scenes and nodes file.");
    
    // Default scene.
    const gltf::Document& doc = result.gltf_result;
    Check(doc.scene == gltf::SceneIndex(0u), "Default scene is incorrect.");

    // Scenes array.
    std::vector<gltf::Scene> scenes = doc.scenes;
    if (scenes.size() == 1u)
    {
      // Index 0.
      std::vector<gltf::NodeIndex> nodes = scenes.at(0u).nodes;
      Check(nodes == std::vector<gltf::NodeIndex>{ gltf::NodeIndex(0u), gltf::NodeIndex(1u), gltf::NodeIndex(2u) }, "Nodes array within first scene element is incorrect.");
    }
    else
    {
      Check(false, "Scenes array is incorrect.");
    }

    // Nodes array.
    std::vector<gltf::Node> nodes = doc.nodes;
    if (nodes.size() == 6u)
    {
      // Index 0.
      std::vector<gltf::NodeIndex> children = nodes.at(0).children;
      Check(children == std::vector<gltf::NodeIndex>{ gltf::NodeIndex(3u), gltf::NodeIndex(4u) }, "Children array within first node element is incorrect.");

      // Index 1.
      std::span<float, 3> translation = nodes.at(1).translation;
      std::span<float, 4> rotation    = nodes.at(1).quaternion;
      std::span<float, 3> scale       = nodes.at(1).scale;
      Check(std::ranges::equal(translation, std::array<float, 3>{ 1.f, 0.f, 0.f }),      "Translation within second node element is incorrect.");
      Check(std::ranges::equal(rotation,    std::array<float, 4>{ 1.f, 0.f, 0.f, 1.f }), "Rotation within second node element is incorrect.");
      Check(std::ranges::equal(scale,       std::array<float, 3>{ 2.f, 1.f, 1.f }),      "Scale within second node element is incorrect.");

      // Index 2.
      std::span<float, 16> matrix = nodes.at(2).matrix;
      Check(std::ranges::equal(matrix, std::array<float, 16>{ 1.f, 0.f, 0.f, 0.f,   0.f, 1.f, 0.f, 0.f,   0.f, 0.f, 1.f, 0.f,   5.f, 6.f, 7.f, 1.f }), "Matrix within third node element is incorrect.");

      // Index 3.
      gltf::MeshIndex mesh = nodes.at(3).mesh;
      Check(mesh == gltf::MeshIndex(4u), "Mesh within fourth node element is incorrect.");

      // Index 4.
      gltf::CameraIndex cam = nodes.at(4).camera;
      Check(cam == gltf::CameraIndex(2u), "Camera within fifth node element is incorrect.");

      // Index 5.
      children    = nodes.at(5).children;
      matrix      = nodes.at(5).matrix;
      mesh        = nodes.at(5).mesh;
      cam         = nodes.at(5).camera;
      translation = nodes.at(5).translation; // Should be default.
      rotation    = nodes.at(5).quaternion;  //
      scale       = nodes.at(5).scale;       //
      Check(children    == std::vector<gltf::NodeIndex>{ gltf::NodeIndex(4u), gltf::NodeIndex(10u) }, "Children array within sixth node element is incorrect.");
      Check(std::ranges::equal(matrix, std::array<float, 16>{ 1.f, 0.f, 0.f, 0.f,   0.f, 1.f, 0.f, 0.f,   0.f, 0.f, 1.f, 0.f,   6.f, 7.f, 8.f, 1.f }), "Matrix within sixth node element is incorrect.");
      Check(mesh        == gltf::MeshIndex(5u),    "Mesh within sixth node element is incorrect.");
      Check(cam         == gltf::CameraIndex(1u),  "Camera within sixth node element is incorrect.");
      Check(std::ranges::equal(translation, std::array<float, 3>{ 0.f, 0.f, 0.f }),      "Translation within sixth node element is incorrect.");
      Check(std::ranges::equal(rotation,    std::array<float, 4>{ 0.f, 0.f, 0.f, 1.f }), "Rotation within sixth node element is incorrect.");
      Check(std::ranges::equal(scale,       std::array<float, 3>{ 1.f, 1.f, 1.f }),      "Scale within sixth node element is incorrect.");

    }
    else
    {
      Check(false, "Nodes array is incorrect.");
    }
  }

  {
    Gltf2ParseResult result = ParseGltf2(std::span<char>(glTF_incorrect));
    Check(result.json_result.error == JsonError::kAbortedByHandler, "Error didn't occure while parsing incorrect glTF scenes and nodes file.");

    // Check error occured at the right element.
    {
      std::vector<gltf::Scene> scenes = result.gltf_result.scenes;
      if (scenes.size() == 1u)
      {
        // Index 0.
        std::vector<gltf::NodeIndex> nodes = scenes.at(0u).nodes;
        Check(nodes == std::vector<gltf::NodeIndex>{ gltf::NodeIndex(0u) }, "Nodes array has more elements then expected.");
      }
      else
      {
        Check(false, "Incorrect glTF file has incorrect scenes array.");
      }

      Check(result.gltf_result.nodes.size() == 0u, "Incorrect glTF file has incorrect nodes array.");
    }
  }

  return TestFailed();
}