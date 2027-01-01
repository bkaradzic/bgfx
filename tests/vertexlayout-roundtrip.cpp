/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "vertexlayout.h"

int main()
{
	using namespace bgfx;

	VertexLayout src;
	src.begin()
		.add(Attrib::Position, 3, AttribType::Float)
		.skip(4)
		.end();

	uint8_t data[32];
	bx::StaticMemoryBlockWriter writer(data, sizeof(data) );
	bx::Error err;
	const int32_t size = bgfx::write(&writer, src, &err);
	if (!err.isOk() )
	{
		return 1;
	}

	VertexLayout dst;
	bx::MemoryReader reader(data, size);
	if (size != bgfx::read(&reader, dst, &err)
	||  !err.isOk()
	||  src.getStride() != dst.getStride() )
	{
		return 2;
	}

	return src.m_hash == dst.m_hash ? 0 : 3;
}
