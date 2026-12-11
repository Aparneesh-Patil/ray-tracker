#ifndef HITTABLE_H
#define HITTABLE_H

#include "ray.h"
#include "aabb.h"

class material;

class hit_record {
public:
  point3 p;

  shared_ptr<material> mat;

  vec3 normal;
  vec3 geometric_normal;

  double t;
  double u = 0.0;
  double v = 0.0;

  bool front_face;

  void set_face_normal(
    const ray& r,
    const vec3& outward_normal) {

    front_face = dot(r.direction(), outward_normal) < 0;

    geometric_normal = front_face ? outward_normal : -1.0 * outward_normal;

    normal = geometric_normal;
  }

  void set_shading_normal(const ray& r, const vec3& interpolated_normal) {

    if (interpolated_normal.near_zero())
      return;

    vec3 n = unit_vector(interpolated_normal);

    // Keep the shading normal in the same
    // hemisphere as the geometric normal.
    if (dot(n, geometric_normal) < 0)
      n = -1.0 * n;

    // Ensure the normal faces the incoming ray.
    if (dot(n, r.direction()) >= 0)
      n = geometric_normal;

    normal = n;
  }
};

class hittable {
  public:
    virtual ~hittable() = default;
    virtual bool hit(const ray& r, interval ray_t, hit_record& rec) const = 0;
    virtual aabb bounding_box() const = 0;
    virtual double pdf_value(const point3& origin, const vec3& direction, double time = 0.0) const { return 0.0; }
    virtual vec3 random(const point3& origin, double time = 0.0) const { return vec3(1, 0, 0); }
};

class translate : public hittable {
  public:
    translate(shared_ptr<hittable> object, const vec3& offset) : object(object), offset(offset) {
      aabb original = object->bounding_box();
      point3 minimum(original.x.min + offset.x(), original.y.min + offset.y(), original.z.min + offset.z());
      point3 maximum(original.x.max + offset.x(), original.y.max + offset.y(), original.z.max + offset.z());
      bbox = aabb(minimum, maximum);
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
      // Transform the ray into object space.
      ray offset_r(r.origin() - offset, r.direction(), r.time());

      // Check for an intersection.
      if (!object->hit(offset_r, ray_t, rec))
        return false;

      // Transform the hit point back into world space.
      rec.p += offset;

      return true;
    }

    aabb bounding_box() const override {
      return bbox;
    }
    
    double pdf_value(const point3& origin, const vec3& direction, double time = 0.0) const override {
      return object->pdf_value(origin - offset, direction, time);
    }
    
    vec3 random(const point3& origin, double time = 0.0) const override { 
      return object->random(origin - offset, time);
    }

  private:
    shared_ptr<hittable> object;
    vec3 offset;
    aabb bbox;
};

class rotate_y : public hittable {
  public:
    rotate_y(shared_ptr<hittable> object, double angle) : object(object) {
      double radians = degrees_to_radians(angle);

      sin_theta = std::sin(radians);
      cos_theta = std::cos(radians);
      aabb original = object->bounding_box();
      point3 minimum(infinity, infinity, infinity);
      point3 maximum(-infinity, -infinity, -infinity);

      // Rotate all eight corners of the bounding box.
      for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
          for (int k = 0; k < 2; k++) {
            double x = i ? original.x.max : original.x.min;
            double y = j ? original.y.max : original.y.min;
            double z = k ? original.z.max : original.z.min;
            double newx = cos_theta * x + sin_theta * z;
            double newz = -sin_theta * x + cos_theta * z;

            minimum = point3(std::fmin(minimum.x(), newx), std::fmin(minimum.y(), y), std::fmin(minimum.z(), newz));
            maximum = point3(std::fmax(maximum.x(), newx), std::fmax(maximum.y(), y), std::fmax(maximum.z(), newz));
          }
        }
      }

      bbox = aabb(minimum, maximum);
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
      // Rotate the ray into object space.
      point3 origin(cos_theta * r.origin().x() - sin_theta * r.origin().z(), r.origin().y(), sin_theta * r.origin().x() + cos_theta * r.origin().z());
      vec3 direction(cos_theta * r.direction().x() - sin_theta * r.direction().z(), r.direction().y(), sin_theta * r.direction().x() + cos_theta * r.direction().z());
      ray rotated_r(origin, direction, r.time());

      // Test the original geometry.
      if (!object->hit(rotated_r, ray_t, rec))
          return false;

      // Rotate the hit point back into world space.
      rec.p = point3(cos_theta * rec.p.x() + sin_theta * rec.p.z(), rec.p.y(), -sin_theta * rec.p.x() + cos_theta * rec.p.z());
      // Rotate the surface normal back into world space.
      rec.normal = vec3(cos_theta * rec.normal.x() + sin_theta * rec.normal.z(), rec.normal.y(), -sin_theta * rec.normal.x() + cos_theta * rec.normal.z());
      // Ensures that rotated instances correctly transform both normals
      rec.geometric_normal = vec3(cos_theta * rec.geometric_normal.x() + sin_theta * rec.geometric_normal.z(), rec.geometric_normal.y(), -sin_theta * rec.geometric_normal.x() + cos_theta * rec.geometric_normal.z());

      return true;
    }

    aabb bounding_box() const override {
      return bbox;
    }

    double pdf_value(const point3& origin, const vec3& direction, double time = 0.0) const override {
      point3 local_origin(cos_theta * origin.x() - sin_theta * origin.z(), origin.y(), sin_theta * origin.x() + cos_theta * origin.z());
      vec3 local_direction(cos_theta * direction.x() - sin_theta * direction.z(), direction.y(), sin_theta * direction.x() + cos_theta * direction.z());
      
      return object->pdf_value(local_origin, local_direction, time);
    }
    
    vec3 random(const point3& origin, double time = 0.0) const override {
      point3 local_origin(cos_theta * origin.x() - sin_theta * origin.z(), origin.y(), sin_theta * origin.x() + cos_theta * origin.z());
      vec3 local_direction = object->random(local_origin, time);

      return vec3(cos_theta * local_direction.x() + sin_theta * local_direction.z(), local_direction.y(), -sin_theta * local_direction.x() + cos_theta * local_direction.z());
    }

  private:
    shared_ptr<hittable> object;

    double sin_theta;
    double cos_theta;

    aabb bbox;
};

#endif