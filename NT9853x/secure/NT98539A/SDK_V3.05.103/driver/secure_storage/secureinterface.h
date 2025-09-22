#ifndef _SECUREINTERFACE_H
#define _SECUREINTERFACE_H

#include <stdbool.h>
#include <stdint.h>


/* UUID of the trusted application */
#define TA_SECURE_STORAGE_UUID \
		{ 0xf4e750bb, 0x1437, 0x4fbf, \
			{ 0x87, 0x85, 0x8d, 0x35, 0x80, 0xc3, 0x49, 0x94 } }
/*
 * TA_SECURE_STORAGE_CMD_READ_RAW - Create and fill a secure storage file
 * param[0] (memref) ID used the identify the persistent object
 * param[1] (memref) Raw data dumped from the persistent object
 * param[2] unused
 * param[3] unused
 */
#define TA_SECURE_STORAGE_CMD_READ_RAW		0

/*
 * TA_SECURE_STORAGE_CMD_WRITE_RAW - Create and fill a secure storage file
 * param[0] (memref) ID used the identify the persistent object
 * param[1] (memref) Raw data to be writen in the persistent object
 * param[2] unused
 * param[3] unused
 */
#define TA_SECURE_STORAGE_CMD_WRITE_RAW		1

/*
 * TA_SECURE_STORAGE_CMD_DELETE - Delete a persistent object
 * param[0] (memref) ID used the identify the persistent object
 * param[1] unused
 * param[2] unused
 * param[3] unused
 */
#define TA_SECURE_STORAGE_CMD_DELETE		2

/**
 * struct TEEC_Context - Represents a connection between a client application
 * and a TEE.
 */
typedef struct {
	/* Implementation defined */
	int fd;
	bool reg_mem;
	bool memref_null;
} SE_TEEC_Context;

/**
 * struct TEEC_Session - Represents a connection between a client application
 * and a trusted application.
 */
typedef struct {
	/* Implementation defined */
	SE_TEEC_Context *ctx;
	unsigned int session_id;
} SE_TEEC_Session;

struct secure_ctx {
	SE_TEEC_Context ctx;
	SE_TEEC_Session sess;
};


unsigned int prepare_tee_session(struct secure_ctx *ctx);
void terminate_tee_session(struct secure_ctx *ctx);
unsigned int read_secure_object(struct secure_ctx *ctx, char *id,
			char *data, unsigned int data_len);
unsigned int write_secure_object(struct secure_ctx *ctx, char *id,
			char *data, unsigned int data_len);
unsigned int delete_secure_object(struct secure_ctx *ctx, char *id);

#endif

