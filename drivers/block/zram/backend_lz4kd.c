// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022. All rights reserved.
 * Description: LZ4KD compression backend for ZRAM
 */

#include <linux/kernel.h>
#include <linux/lz4kd.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>

#include "backend_lz4kd.h"

struct lz4kd_ctx {
	void *mem;
};

static void lz4kd_release_params(struct zcomp_params *params)
{
}

static int lz4kd_setup_params(struct zcomp_params *params)
{
	return 0;
}

static void lz4kd_destroy(struct zcomp_ctx *ctx)
{
	struct lz4kd_ctx *zctx = ctx->context;

	if (!zctx)
		return;

	vfree(zctx->mem);
	kfree(zctx);
}

static int lz4kd_create(struct zcomp_params *params, struct zcomp_ctx *ctx)
{
	struct lz4kd_ctx *zctx;

	zctx = kzalloc(sizeof(*zctx), GFP_KERNEL);
	if (!zctx)
		return -ENOMEM;

	zctx->mem = vmalloc(lz4kd_encode_state_bytes_min());
	if (!zctx->mem) {
		kfree(zctx);
		return -ENOMEM;
	}

	ctx->context = zctx;
	return 0;
}

static int lz4kd_compress(struct zcomp_params *params, struct zcomp_ctx *ctx,
			  struct zcomp_req *req)
{
	struct lz4kd_ctx *zctx = ctx->context;
	int ret;

	ret = lz4kd_encode(zctx->mem, req->src, req->dst,
			   req->src_len, req->dst_len, 0);
	if (ret < 0)
		return -EINVAL;
	/*
	 * lz4kd_encode() returns 0 (LZ4K_STATUS_INCOMPRESSIBLE) when a page
	 * cannot fit below out_limit (PAGE_SIZE). Report src_len so zram
	 * stores the page uncompressed as ZRAM_HUGE instead of failing I/O.
	 */
	req->dst_len = ret ? ret : req->src_len;
	return 0;
}

static int lz4kd_decompress(struct zcomp_params *params, struct zcomp_ctx *ctx,
			    struct zcomp_req *req)
{
	int ret;

	ret = lz4kd_decode(req->src, req->dst, req->src_len, req->dst_len);
	if (ret < 0)
		return -EINVAL;
	return 0;
}

const struct zcomp_ops backend_lz4kd = {
	.compress	= lz4kd_compress,
	.decompress	= lz4kd_decompress,
	.create_ctx	= lz4kd_create,
	.destroy_ctx	= lz4kd_destroy,
	.setup_params	= lz4kd_setup_params,
	.release_params	= lz4kd_release_params,
	.name		= "lz4kd",
};
