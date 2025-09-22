#include "http_user_list.h"
#include "rs_securec.h"

HttpUserList::HttpUserList()
{
	m_u32UserNum = 0;
	pthread_rwlock_init(&m_UserList_mutex, NULL);
}

HttpUserList::~HttpUserList()
{
	pthread_rwlock_destroy(&m_UserList_mutex); 
}

U32 HttpUserList::AddUserIntoList(USERINFO_S *pUser)
{
	USERINFO_S *pNewUser = NULL;
	U32 u32UserNum = 0;

	if(pUser == NULL)
	{
		return u32UserNum;
	}

	pNewUser = new USERINFO_S;
	if(pNewUser == NULL)
	{
		return u32UserNum;
	}
	rs_memcpy_s(pNewUser, sizeof(USERINFO_S), pUser, sizeof(USERINFO_S));

	pthread_rwlock_wrlock(&m_UserList_mutex);
	u32UserNum = ((++m_u32UserNum != 0) ? m_u32UserNum : ++m_u32UserNum); 
	pNewUser->u32UserNum = u32UserNum;

	m_pUserList.push_back(*pNewUser);
	
	pthread_rwlock_unlock(&m_UserList_mutex);
	delete pNewUser;
	return u32UserNum;
}

S32 HttpUserList::DeleteUserInfoList(U32 u32UserNum)
{
	S32 s32Ret = 0;

	if((m_pUserList.empty()) || (u32UserNum == 0))
	{
		return -1;
	}

	pthread_rwlock_wrlock(&m_UserList_mutex);			
	for (m_pUserListIterator = m_pUserList.begin(); 
		   m_pUserListIterator != m_pUserList.end(); 
			++m_pUserListIterator) 
	{
		if(m_pUserListIterator->u32UserNum == u32UserNum)
		{
			m_pUserListIterator = m_pUserList.erase(m_pUserListIterator);
			break;
		}
	}
	pthread_rwlock_unlock(&m_UserList_mutex);
	return s32Ret;
	
}

USERINFO_S * HttpUserList::FindUserInfo(U32 u32UserNum)
{
	USERINFO_S *pTmpUser = NULL;
		
	if(m_pUserList.empty() || (u32UserNum == 0))
	{
		return pTmpUser;
	}
	
	for (m_pUserListIterator = m_pUserList.begin(); 
		   m_pUserListIterator != m_pUserList.end(); 
			++m_pUserListIterator) 
	{
		if(m_pUserListIterator->u32UserNum == u32UserNum)
			pTmpUser = &(*m_pUserListIterator);
	}
					
	return pTmpUser;
}

S32 HttpUserList::RequestUserListUserID(USERINFO_S *pUser)
{
	if(pUser == NULL)
	{
		return -1;
	}

	pUser->bRunFlag = false;

	if((pUser->u32UserNum = AddUserIntoList(pUser)) == 0)
	{
		return -1;
	}

	return 0;
}

S32 HttpUserList::ReleaseUserListUserID(U32 u32UserID)
{
	USERINFO_S *pUser = NULL;

	pthread_rwlock_rdlock(&m_UserList_mutex);
	if((pUser = FindUserInfo(u32UserID)) == NULL){
		pthread_rwlock_unlock(&m_UserList_mutex);
		return -1;
	}

	pUser->bRunFlag = false;
	pthread_rwlock_unlock(&m_UserList_mutex);

	return DeleteUserInfoList(u32UserID);
}
		
S32 HttpUserList::SetUserInfo(USERINFO_S *User, bool cover)
{
	USERINFO_S *pUser = NULL;
	U32 u32UserID = User->u32UserNum;

	pthread_rwlock_rdlock(&m_UserList_mutex);
	if((pUser = FindUserInfo(u32UserID)) == NULL)
	{
		pthread_rwlock_unlock(&m_UserList_mutex);
		return -1;
	}
	if(!cover)
	{
		pUser->bRunFlag = User->bRunFlag;
		//pUser->cb = User->cb;
	}
	else
	{
		rs_memcpy_s(pUser,sizeof(USERINFO_S),User,sizeof(USERINFO_S));
	}
	pthread_rwlock_unlock(&m_UserList_mutex);

	return 0;
}

S32 HttpUserList::CheckUserInfo(U32 u32UserNum)
{
	pthread_rwlock_rdlock(&m_UserList_mutex);
	if((FindUserInfo(u32UserNum)) == NULL)
	{
		pthread_rwlock_unlock(&m_UserList_mutex);
		return -1;
	}
	pthread_rwlock_unlock(&m_UserList_mutex);

	return 0;
}

 
