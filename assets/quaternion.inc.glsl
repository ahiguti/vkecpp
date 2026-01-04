
vec4 quat_multiply(vec4 a, vec4 b) {
  return vec4(
    a.w * b.xyz + b.w * a.xyz + cross(a.xyz, b.xyz),
    a.w * b.w - dot(a.xyz, b.xyz)
  );
}

vec4 quat_conjugate(vec4 q) {
  return vec4(-q.xyz, q.w);
}

vec4 quat_inverse(vec4 q) {
  return vec4(-q.xyz, q.w) / dot(q, q);
}

vec3 quat_rotate(vec4 q, vec3 v) {
  vec3 t = 2.0 * cross(q.xyz, v);
  return v + q.w * t + cross(q.xyz, t);
}

mat3 quat_to_mat3(vec4 q) {
  float x = q.x, y = q.y, z = q.z, w = q.w;
  float xx = x * x, yy = y * y, zz = z * z;
  float xy = x * y, yz = y * z, zx = z * x;
  float wx = w * x, wy = w * y, wz = w * z;
  return mat3(
    1.0 - 2.0 * (yy + zz), 2.0 * (xy - wz), 2.0 * (zx + wy),
    2.0 * (xy + wz), 1.0 - 2.0 * (xx + zz), 2.0 * (yz - wx),
    2.0 * (zx - wy), 2.0 * (yz + wx), 1.0 - 2.0 * (xx + yy)
  );
}

vec4 quat_from_mat3(mat3 m) {
  float trace = m[0][0] + m[1][1] + m[2][2];
  if (trace > 0.0) {
    float s = sqrt(trace + 1.0) * 2.0;
    float inv_s = 1.0 / s;
    return vec4(
      (m[2][1] - m[1][2]) * inv_s,
      (m[0][2] - m[2][0]) * inv_s,
      (m[1][0] - m[0][1]) * inv_s,
      s * 0.25
    );
  } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
    float s = sqrt(1.0 + m[0][0] - m[1][1] - m[2][2]) * 2.0;
    float inv_s = 1.0 / s;
    return vec4(
      s * 0.25,
      (m[0][1] + m[1][0]) * inv_s,
      (m[0][2] + m[2][0]) * inv_s,
      (m[1][2] - m[2][1]) * inv_s
    );
  } else if (m[1][1] > m[2][2]) {
    float s = sqrt(1.0 + m[1][1] - m[0][0] - m[2][2]) * 2.0;
    float inv_s = 1.0 / s;
    return vec4(
      (m[0][1] + m[1][0]) * inv_s,
      s * 0.25,
      (m[1][2] + m[2][1]) * inv_s,
      (m[0][2] - m[2][0]) * inv_s
    );
  } else {
    float s = sqrt(1.0 + m[2][2] - m[0][0] - m[1][1]) * 2.0;
    float inv_s = 1.0 / s;
    return vec4(
      (m[0][2] + m[2][0]) * inv_s,
      (m[1][2] + m[2][1]) * inv_s,
      s * 0.25,
      (m[1][0] - m[0][1]) * inv_s
    );
  }
}

vec4 quat_from_axis_angle(vec3 axis_normalized, float angle_radians) {
  float half_angle = angle_radians * 0.5;
  float s = sin(half_angle);
  return vec4(axis_normalized * s, cos(half_angle));
}

vec4 quat_slerp(vec4 a, vec4 b, float t, float epsilon_mix) {
  float dot_ab = dot(a, b);
  if (dot_ab < 0.0) {
    b = -b;
    dot_ab = -dot_ab;
  }
  if (dot_ab > 1.0 - epsilon_mix) {
    return normalize(mix(a, b, t));
  } else {
    float theta_0 = acos(dot_ab);
    float theta = theta_0 * t;
    vec4 relative_vec = normalize(b - a * dot_ab);
    return a * cos(theta) + relative_vec * sin(theta);
  }
}
