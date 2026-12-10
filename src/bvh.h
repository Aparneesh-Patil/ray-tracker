#ifndef BVH_H
#define BVH_H

#include "hittable_list.h"

#include <algorithm>
#include <stdexcept>

class bvh_node : public hittable {
public:
    explicit bvh_node(hittable_list list) : bvh_node(list.objects, 0, list.objects.size()) {}

    bvh_node(std::vector<shared_ptr<hittable>>& objects, std::size_t start, std::size_t end) {
        if (start >= end || end > objects.size())
            throw std::runtime_error("Invalid or empty BVH range");

        // Find a box enclosing this group.
        for (std::size_t i = start; i < end; ++i)
            bbox = aabb(bbox, objects[i]->bounding_box());

        std::size_t count = end - start;

        if (count == 1) {
            left = objects[start];
            return;
        }

        int axis = bbox.longest_axis();

        auto comparator = [axis](
            const shared_ptr<hittable>& a,
            const shared_ptr<hittable>& b
        ) {
            return a->bounding_box().axis_interval(axis).min
                 < b->bounding_box().axis_interval(axis).min;
        };

        std::sort(
            objects.begin() + start,
            objects.begin() + end,
            comparator
        );

        if (count == 2) {
            left = objects[start];
            right = objects[start + 1];
        }
        else {
            std::size_t middle = start + count / 2;

            left = make_shared<bvh_node>(
                objects, start, middle
            );

            right = make_shared<bvh_node>(
                objects, middle, end
            );
        }
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        if (!bbox.hit(r, ray_t))
            return false;

        bool hit_left = left->hit(r, ray_t, rec);

        // A leaf has only one child.
        if (!right)
            return hit_left;

        bool hit_right = right->hit(
            r,
            interval(ray_t.min, hit_left ? rec.t : ray_t.max),
            rec
        );

        return hit_left || hit_right;
    }

    aabb bounding_box() const override {
        return bbox;
    }

private:
    shared_ptr<hittable> left;
    shared_ptr<hittable> right;
    aabb bbox;
};

#endif