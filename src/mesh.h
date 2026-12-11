#ifndef MESH_H
#define MESH_H

#include "hittable_list.h"
#include "triangle.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// Stores the three possible indices of an OBJ face vertex.
struct obj_index {
    int vertex = -1;
    int uv = -1;
    int normal = -1;
};

// Convert an OBJ index into a C++ array index.
inline int resolve_obj_index(
    const std::string& text,
    int count) {

    if (text.empty())
        return -1;

    std::size_t used;

    int index = std::stoi(text, &used);

    if (used != text.size())
        throw std::runtime_error(
            "Invalid OBJ index"
        );

    int resolved =
        index > 0
        ? index - 1
        : count + index;

    if (index == 0 ||
        resolved < 0 ||
        resolved >= count) {

        throw std::runtime_error(
            "OBJ index out of range"
        );
    }

    return resolved;
}

// Parse v, v/vt, v//vn, or v/vt/vn.
inline obj_index parse_obj_index(
    const std::string& token,
    int vertex_count,
    int uv_count,
    int normal_count) {

    obj_index result;

    auto slash1 = token.find('/');

    // Vertex index.
    result.vertex = resolve_obj_index(
        token.substr(0, slash1),
        vertex_count
    );

    if (result.vertex < 0)
        throw std::runtime_error(
            "Missing OBJ vertex index"
        );

    if (slash1 == std::string::npos)
        return result;

    auto slash2 = token.find('/', slash1 + 1);

    // Texture coordinate index.
    std::string uv_text = token.substr(
        slash1 + 1,

        slash2 == std::string::npos
            ? std::string::npos
            : slash2 - slash1 - 1
    );

    result.uv = resolve_obj_index(
        uv_text,
        uv_count
    );

    // Normal index.
    if (slash2 != std::string::npos) {

        result.normal = resolve_obj_index(
            token.substr(slash2 + 1),
            normal_count
        );
    }

    return result;
}

inline hittable_list load_obj(
    const std::string& filename,
    shared_ptr<material> mat,
    bool smooth = true) {

    std::ifstream file(filename);

    if (!file)
        throw std::runtime_error(
            "Cannot open OBJ file: " + filename
        );

    std::vector<point3> vertices;
    std::vector<vec3> texcoords;
    std::vector<vec3> normals;

    hittable_list mesh;

    std::string line;

    int line_number = 0;
    int smooth_triangle_count = 0;

    while (std::getline(file, line)) {

        ++line_number;

        auto comment = line.find('#');

        if (comment != std::string::npos)
            line.erase(comment);

        std::istringstream input(line);

        std::string type;

        input >> type;

        // Vertex positions.
        if (type == "v") {

            double x, y, z;

            if (!(input >> x >> y >> z))
                throw std::runtime_error(
                    "Invalid OBJ vertex on line "
                    + std::to_string(line_number)
                );

            vertices.emplace_back(x, y, z);
        }

        // Texture coordinates.
        else if (type == "vt") {

            double u;
            double v = 0;

            if (!(input >> u))
                throw std::runtime_error(
                    "Invalid OBJ texture coordinate"
                );

            input >> v;

            texcoords.emplace_back(u, v, 0);
        }

        // Vertex normals.
        else if (type == "vn") {

            double x, y, z;

            if (!(input >> x >> y >> z))
                throw std::runtime_error(
                    "Invalid OBJ normal on line "
                    + std::to_string(line_number)
                );

            vec3 n(x, y, z);

            if (n.near_zero())
                throw std::runtime_error(
                    "Invalid zero-length normal"
                );

            normals.push_back(unit_vector(n));
        }

        // Faces.
        else if (type == "f") {

            std::vector<obj_index> face;

            std::string token;

            while (input >> token) {

                face.push_back(
                    parse_obj_index(
                        token,
                        static_cast<int>(vertices.size()),
                        static_cast<int>(texcoords.size()),
                        static_cast<int>(normals.size())
                    )
                );
            }

            if (face.size() < 3)
                throw std::runtime_error(
                    "Face has fewer than 3 vertices"
                );

            // Fan triangulation.
            for (std::size_t i = 1;
                 i + 1 < face.size();
                 ++i) {

                obj_index a = face[0];
                obj_index b = face[i];
                obj_index c = face[i + 1];

                // Default texture coordinates.
                vec3 uv_a(0, 0, 0);
                vec3 uv_b(1, 0, 0);
                vec3 uv_c(0, 1, 0);

                // Use imported UV coordinates.
                if (a.uv >= 0 &&
                    b.uv >= 0 &&
                    c.uv >= 0) {

                    uv_a = texcoords[a.uv];
                    uv_b = texcoords[b.uv];
                    uv_c = texcoords[c.uv];
                }

                // Create a triangle.
                auto tri = make_shared<triangle>(
                    vertices[a.vertex],
                    vertices[b.vertex],
                    vertices[c.vertex],
                    mat,
                    uv_a,
                    uv_b,
                    uv_c
                );

                // Assign imported vertex normals.
                if (smooth &&
                    a.normal >= 0 &&
                    b.normal >= 0 &&
                    c.normal >= 0) {

                    tri->set_vertex_normals(
                        normals[a.normal],
                        normals[b.normal],
                        normals[c.normal]
                    );

                    ++smooth_triangle_count;
                }

                mesh.add(tri);
            }
        }
    }

    if (mesh.objects.empty())
        throw std::runtime_error(
            "OBJ contains no faces: " + filename
        );

    // Print loading statistics to the terminal.
    std::clog << "Loaded OBJ: " << filename << '\n';

    std::clog << "Vertices: "
              << vertices.size() << '\n';

    std::clog << "Texture coordinates: "
              << texcoords.size() << '\n';

    std::clog << "Vertex normals: "
              << normals.size() << '\n';

    std::clog << "Triangles: "
              << mesh.objects.size() << '\n';

    std::clog << "Smooth triangles: "
              << smooth_triangle_count << '\n';

    return mesh;
}

#endif