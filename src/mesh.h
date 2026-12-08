#ifndef MESH_H
#define MESH_H

#include "hittable_list.h"
#include "triangle.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

inline hittable_list load_obj(const std::string& filename, shared_ptr<material> mat) {
    std::ifstream file(filename);

    if (!file)
        throw std::runtime_error("Cannot open OBJ file: " + filename);

    std::vector<point3> vertices;
    hittable_list mesh;

    std::string line;
    int line_number = 0;

    while (std::getline(file, line)) {
        ++line_number;

        auto comment = line.find('#');
        if (comment != std::string::npos)
            line.erase(comment);

        std::istringstream input(line);
        std::string type;
        input >> type;

        if (type == "v") {
            double x, y, z;

            if (!(input >> x >> y >> z)) {
                throw std::runtime_error(
                    "Invalid vertex on OBJ line "
                    + std::to_string(line_number)
                );
            }

            vertices.emplace_back(x, y, z);
        }
        else if (type == "f") {
            std::vector<int> face;
            std::string token;

            while (input >> token) {
                std::string index_text = token.substr(0, token.find('/'));

                int index;
                try {
                    std::size_t used;
                    index = std::stoi(index_text, &used);

                    if (used != index_text.size())
                        throw std::invalid_argument("Invalid index");
                }
                catch (const std::exception&) {
                    throw std::runtime_error(
                        "Invalid face index on OBJ line "
                        + std::to_string(line_number)
                    );
                }

                int count = static_cast<int>(vertices.size());
                int resolved = index > 0 ? index - 1 : count + index;

                if (index == 0 || resolved < 0 || resolved >= count) {
                    throw std::runtime_error(
                        "Vertex index out of range on OBJ line "
                        + std::to_string(line_number)
                    );
                }

                face.push_back(resolved);
            }

            if (face.size() < 3) {
                throw std::runtime_error(
                    "Face has fewer than 3 vertices on OBJ line "
                    + std::to_string(line_number)
                );
            }

            for (std::size_t i = 1; i + 1 < face.size(); ++i) {
                mesh.add(make_shared<triangle>(
                    vertices[face[0]],
                    vertices[face[i]],
                    vertices[face[i + 1]],
                    mat
                ));
            }
        }
    }

    if (mesh.objects.empty())
        throw std::runtime_error("OBJ contains no faces: " + filename);

    return mesh;
}

#endif