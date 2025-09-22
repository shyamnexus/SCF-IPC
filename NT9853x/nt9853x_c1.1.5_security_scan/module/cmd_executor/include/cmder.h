#ifndef CMDER_H
#define CMDER_H

#if 0
#define SMART_MAX_ATTRIBUTE_NUM 30
typedef struct _attribute_list_s_
{
    unsigned char id;
    char attribute_name[24];
    char status;
    unsigned short flags;
    char thresh[4];
    char value[4];
    char worst[4];
    char raw_value[24];
}attribute_list_s;

typedef struct _param_smart_s_
{
	int optchar;
	char optarg[12];
    char devname[12];
	int whole_evaluation;/*1-passed,0-failed,-1-unknow*/
	int result;
	int progress;
	int attribute_count;
    attribute_list_s attribute[SMART_MAX_ATTRIBUTE_NUM];
}param_smart_s;
#endif

class LocalSocketClient;
class CmdExecutor;

class Cmder
{
public:
	~Cmder() { }
    static void init();

    static int system(const char *cmd, bool quick = true);
    static int nandcrc_mtd(const char *mtd, int offset, unsigned int *buf, int bufLen);
    static int nandread_mtd(const char *mtd, int offset, char *buf, unsigned int bufLen);
    static int nandwrite_mtd(const char *mtd, int offset, const char *buf, int bufLen);
    static int nandwrite_mtd_upgrade(char *mtd, int offset, char *buf, int bufLen);
    static bool isReady();

private:
    Cmder();

    static CmdExecutor *executor()
    { return m_pSelf->m_pExec; }

    LocalSocketClient *m_pClient;
    CmdExecutor *m_pExec;

    static Cmder *m_pSelf;
};

#endif // CMDER_H
