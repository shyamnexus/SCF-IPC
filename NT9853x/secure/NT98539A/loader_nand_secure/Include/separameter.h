
#ifndef __SEPARAMETER_H__
#define __SEPARAMETER_H__

// ����˫���ݵײ��߼��õ��Ĳ���
struct UbootDrvParam_S
{
    char s8BootPartition; // ����������ʶ��0x11������A������0x22������ B ����������ֵ���쳣���״����У�Ĭ������ A ����
    char s8CrcCheckA;     // ������С������Ҫ�õ���A ���� crc У���ʶ��0xaa��У��ɹ���0x55��У��ʧ�ܣ�����ֵ��δУ��
    char s8CrcCheckB;     // ������С������Ҫ�õ���B ���� crc У���ʶ��0xaa��У��ɹ���0x55��У��ʧ�ܣ�����ֵ��δУ��
    char s8BootAcnt;      // ������С������Ҫ�õ���A �����Ƿ�ǿ�����б�ʶ
    char s8BootBcnt;      // ������С������Ҫ�õ���B �����Ƿ�ǿ�����б�ʶ
};


// ����˫�����ϲ��߼��õ��Ĳ���
struct AppDrvParam_S
{
    unsigned long long u64APartCrcPts; // A ���� crc ֵ���µ�ʱ�����UTC����ȷ���룩
    unsigned int u32APartSize[32];     // A �����������ֽڴ�С������ crc У��ʱ�ĳ��ȣ�����˳��ο� IPC_UPGRADE_PART_E��
    unsigned int u32APartCrc[32];      // A ���������� crc ֵ������˳��ο� IPC_UPGRADE_PART_E��
    unsigned long long u64BPartCrcPts; // B ���� crc ֵ���µ�ʱ�����UTC����ȷ���룩
    unsigned int u32BPartSize[32];     // B �����������ֽڴ�С������ crc У��ʱ�ĳ��ȣ�����˳��ο� IPC_UPGRADE_PART_E��
    unsigned int u32BPartCrc[32];      // B ���������� crc ֵ������˳��ο� IPC_UPGRADE_PART_E��
};
#endif
