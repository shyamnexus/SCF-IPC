#include <err.h>
#include <stdio.h>
#include <string.h>

#include "secureinterface.h"
#include <tee_client_api.h>

unsigned int prepare_tee_session(struct secure_ctx *ctx)
{
	TEEC_UUID uuid = TA_SECURE_STORAGE_UUID;
	unsigned int origin;
	unsigned int res;

	/* Initialize a context connecting us to the TEE */
	res = TEEC_InitializeContext(NULL, (TEEC_Context *)&ctx->ctx);
	if (res != TEEC_SUCCESS)
	{
		errx(1, "TEEC_InitializeContext failed with code 0x%x", res);
        return res;
	}

	/* Open a session with the TA */
	res = TEEC_OpenSession((TEEC_Context *)&ctx->ctx, (TEEC_Session *)&ctx->sess, &uuid,
			       TEEC_LOGIN_PUBLIC, NULL, NULL, &origin);
	if (res != TEEC_SUCCESS)
	{
		errx(1, "TEEC_Opensession failed with code 0x%x origin 0x%x",
			res, origin);
        return res;
	}

    printf("[libsecureinterface.so] Compile time:[%s %s]\n", __DATE__,__TIME__);
    return TEEC_SUCCESS;
}

void terminate_tee_session(struct secure_ctx *ctx)
{
	TEEC_CloseSession((TEEC_Session *)&ctx->sess);
	TEEC_FinalizeContext((TEEC_Context *)&ctx->ctx);
}

unsigned int read_secure_object(struct secure_ctx *ctx, char *id,
			char *data, unsigned int data_len)
{
	TEEC_Operation op;
	unsigned int origin;
	unsigned int res;
	size_t id_len = strlen(id);

	memset(&op, 0, sizeof(op));
	op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
					 TEEC_MEMREF_TEMP_OUTPUT,
					 TEEC_NONE, TEEC_NONE);

	op.params[0].tmpref.buffer = id;
	op.params[0].tmpref.size = id_len;

	op.params[1].tmpref.buffer = data;
	op.params[1].tmpref.size = data_len;

	res = TEEC_InvokeCommand((TEEC_Session *)&ctx->sess,
				 TA_SECURE_STORAGE_CMD_READ_RAW,
				 &op, &origin);
	switch (res) {
	case TEEC_SUCCESS:
	case TEEC_ERROR_SHORT_BUFFER:
	case TEEC_ERROR_ITEM_NOT_FOUND:
		break;
	default:
		printf("Command READ_RAW failed: 0x%x / %u\n", res, origin);
	}

	return res;
}

unsigned int write_secure_object(struct secure_ctx *ctx, char *id,
			char *data, unsigned int data_len)
{
	TEEC_Operation op;
	unsigned int origin;
	unsigned int res;
	size_t id_len = strlen(id);

	memset(&op, 0, sizeof(op));
	op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
					 TEEC_MEMREF_TEMP_INPUT,
					 TEEC_NONE, TEEC_NONE);

	op.params[0].tmpref.buffer = id;
	op.params[0].tmpref.size = id_len;

	op.params[1].tmpref.buffer = data;
	op.params[1].tmpref.size = data_len;

	res = TEEC_InvokeCommand((TEEC_Session *)&ctx->sess,
				 TA_SECURE_STORAGE_CMD_WRITE_RAW,
				 &op, &origin);
	if (res != TEEC_SUCCESS)
		printf("Command WRITE_RAW failed: 0x%x / %u\n", res, origin);

	switch (res) {
	case TEEC_SUCCESS:
		break;
	default:
		printf("Command WRITE_RAW failed: 0x%x / %u\n", res, origin);
	}

	return res;
}

unsigned int delete_secure_object(struct secure_ctx *ctx, char *id)
{
	TEEC_Operation op;
	unsigned int origin;
	unsigned int res;
	size_t id_len = strlen(id);

	memset(&op, 0, sizeof(op));
	op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
					 TEEC_NONE, TEEC_NONE, TEEC_NONE);

	op.params[0].tmpref.buffer = id;
	op.params[0].tmpref.size = id_len;

	res = TEEC_InvokeCommand((TEEC_Session *)&ctx->sess,
				 TA_SECURE_STORAGE_CMD_DELETE,
				 &op, &origin);

	switch (res) {
	case TEEC_SUCCESS:
	case TEEC_ERROR_ITEM_NOT_FOUND:
		break;
	default:
		printf("Command DELETE failed: 0x%x / %u\n", res, origin);
	}

	return res;
}

