$input v_normal, v_position

/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "../common/common.sh"

uniform vec4 u_clipPlanes[6];

void main()
{
	// The normal mesh pass clips against every active plane.
	for (int ii = 0; ii < 6; ++ii)
	{
		float clipDistance = dot(v_position, u_clipPlanes[ii].xyz) + u_clipPlanes[ii].w;
		if (clipDistance > 0.0)
		{
			discard;
		}
	}

	// The model transform only translates and uniformly scales the mesh, so
	// an object-space normal can be lit by a fixed object-space direction.
	vec3 normal = normalize(v_normal);
	vec3 lightDirection = normalize(vec3(0.7, 1.0, -0.8));
	float diffuse = max(dot(normal, lightDirection), 0.0);
	vec3 baseColor = vec3(0.68, 0.70, 0.73);
	vec3 litColor = baseColor * (0.25 + 1.05 * diffuse);
	gl_FragColor = vec4(min(litColor, vec3(1.0, 1.0, 1.0)), 1.0);
}
