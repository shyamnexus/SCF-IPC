#!/user/bin/python3

import os
import json
import os.path
import copy
#from copy import deepcopy

store_cfg_json = './store_cfg.json'
store_used_branch = '8.2.4/UsedBranch'
export_curver = './store_hashVer.json'

import_public = './public/store_hashVer.json'
import_workpath = ''

push_branchpath = 'IPCNormal'
push_branchname = 'cus_TestHuoni_C1.1.5_normal'
clone_curl = 'git@git.raysharp.cn:camera/ipc_general/source_code/ipc_cloud.git'

class ImportAppointLibs(object):
    def __init__(self, hashJson_file):
        self._curcwd = os.getcwd()
        self._hashjson_file = hashJson_file
        self._hash_ver_data = None
        self._curlibs_mode = '' #'Open Libs', 'Plug Libs', 'Device Image' 
        self._libs_mode_getcb = {'Plug Libs':self._getPluglibsData, 'Open Libs':self._getOpenlibsData, 'Device Image':self._getDeviceImage}
        
        self.LoadData()

    def GetCurCwd(self):
        return self._curcwd
    
    def SetImportCurLibsMode(self, libsMode):
        self._curlibs_mode = libsMode

    def LoadData(self):
        try:
            fp=open(self._hashjson_file,'r')
            self._hash_ver_data = json.load(fp)
            fp.close()
        except Exception as e:
            print("ImportAppointLibs LoadData() failed: ", e)
            self._hash_ver_data={}

    def _getPluglibsData(self):
        tlist = self._hash_ver_data.get('plug_lib', [])
        if tlist is None:
            tlist = []
        return tlist    
    
    def _getOpenlibsData(self):
        tlist = self._hash_ver_data.get('open_lib', [])
        if tlist is None:
            tlist = []
        return tlist
    
    def _getDeviceImage(self):
        tlist = self._hash_ver_data.get('device_image', [])
        if tlist is None:
            tlist = []
        return tlist
    
    def GetImportLibsLists4Mode(self):
        return self._libs_mode_getcb[self._curlibs_mode]()
    
    def _verData2dict(self, verdata):
        t_dc_data = {}

        for tnode in verdata:
            t_lt_data = []
            t_storeName = tnode['store_name']
            t_hasHval = tnode['hashVal']
            t_verDate = tnode['vreDate']

            t_lt_data.append(t_hasHval)
            t_lt_data.append(t_verDate)
            t_dc_data[t_storeName] = t_lt_data
        
        return t_dc_data
    
    def GetPubImportlibs4Mode(self):
        t_lt_data = self.GetImportLibsLists4Mode()
        t_dict = self._verData2dict(t_lt_data)
        return t_dict
    
    #def __del__(self):
    #    print('__del__ called!!!')

class CfgDataManage(object):
    def __init__(self, json_file):
        self._cfgjson_file = json_file
        self._cfgdata = None
        self._curcwd = os.getcwd()
        self._curlibs_mode = '' #'Open Libs', Plug Libs
        self._libs_mode_getcb = {'Plug Libs':self._getPluglibLists, 'Open Libs':self._getOpenlibLists, 'Device Image':self._getDeviceImage}
        self._libs_mode_setcb = {'Plug Libs':self._setPluglibLists, 'Open Libs':self._setOpenlibLists, 'Device Image':self._setDeviceImage}

        self.LoadData()

    #def __del__(self):
    #    print('CfgDataManage __del__ called!!!')

    def GetCurCwd(self):
        return self._curcwd
    
    def SetCurLibsMode(self, libsMode):
        self._curlibs_mode = libsMode

    def LoadData(self):
        try:
            fp=open(self._cfgjson_file,'r')
            self._cfgdata = json.load(fp)
            fp.close()
        except Exception as e:
            print('CfgDataManage LoadData() failed: ', e)
            self._cfgdata={}

    def SaveData(self):
        print(self._cfgdata)
        fp = open(self._cfgjson_file, 'w')
        json.dump(self._cfgdata, fp)
        fp.close()

    def GetWorkPath(self):
        return self._cfgdata.get('git_work_path', {})

    def SetWorkPath(self, workpath):
        tdict_data = {}

        tdict_data['gitpath'] = workpath
        self._cfgdata['git_work_path'] = tdict_data

    def _getPluglibLists(self):
        tlist = self._cfgdata.get('plug_lib', [])
        if tlist is None:
            tlist = []
        return copy.deepcopy(tlist)
    
    def _setPluglibLists(self, pluglistData):
        self._cfgdata['plug_lib'] = copy.deepcopy(pluglistData)

    def _getOpenlibLists(self):
        tlist = self._cfgdata.get('open_lib', [])
        if tlist is None:
            tlist = []
        return copy.deepcopy(tlist)
    
    def _getDeviceImage(self):
        tlist = self._cfgdata.get('device_image', [])
        if tlist is None:
            tlist = []
        return copy.deepcopy(tlist)
    
    def _setOpenlibLists(self, pluglistData):
        self._cfgdata['open_lib'] = copy.deepcopy(pluglistData)

    def _setDeviceImage(self, imagelistData):
        self._cfgdata['device_image'] = copy.deepcopy(imagelistData)

    def GetLibsLists4Mode(self):
        return self._libs_mode_getcb[self._curlibs_mode]()
    
    def SetLibsLists4Mode(self, pluglistData):
        self._libs_mode_setcb[self._curlibs_mode](pluglistData)

    def PrintCfgData(self):
        print(self._cfgdata)

def menu_comm_display(dict_menu):
    print('---------------------------------------------------------')
    for key in dict_menu:
        print('[%s]: <%s>'%(key, dict_menu[key]))
    print('---------------------------------------------------------')

def print_red(print_str):
    print('\033[1;31m %s \033[0m'%(print_str))

def git_CloneOrUpdate_libs(cfgData, gitUrlInfo):
    dict_workpath = cfgData.GetWorkPath()
    t_workpath_prefix = dict_workpath.get('gitpath', './')
    if(t_workpath_prefix is None):
        print('Work Path Prefix is None!!!')
        return
    
    t_workpath = t_workpath_prefix+"/"+gitUrlInfo['Relative_path']
    if(False == os.path.isdir(t_workpath)): 
        print("mkdir -p "+t_workpath)       
        os.system("mkdir -p "+t_workpath)

    t_store_name = gitUrlInfo['store_name']
    t_branch = gitUrlInfo['branch_name']
    t_gitcurl = gitUrlInfo['git_url']

    os.chdir(t_workpath)
    print("WorkPath: %s"%(t_workpath))    
    if(os.path.exists('./.git') == True):
        t_cmd = 'git switch '+t_branch+';'
        t_cmd += 'git pull;git log -1 --format=\"%H %cI\"'+';'
        t_cmd += 'git switch '+store_used_branch+';'
        t_cmd += 'git branch -a' 
        print('CMD: %s'%(t_cmd))
        os.system(t_cmd)
    else:
        t_cmd = 'git clone -b '+t_branch+' '+t_gitcurl+' '+t_workpath+';'
        print('CMD: %s'%(t_cmd))
        os.system(t_cmd)

        t_cmd_1 = 'git log -1 --format=\"%H\"'
        hval = os.popen(t_cmd_1).read().strip('\r\n')
        print('HashVAL: %s'%(hval))  

        t_cmd_2 = 'git switch -c '+store_used_branch+' '+hval+';'
        t_cmd_2 += 'git branch -a'
        print('CMD: %s'%(t_cmd_2))
        os.system(t_cmd_2)

    os.chdir(cfgData.GetCurCwd())

def git_VersionInfo(cfgData, workpath_prefix, gitInfo):
    t_dc_data = {}
    
    t_rela_path = gitInfo['Relative_path']
    t_store_name = gitInfo['store_name']
    t_branch = gitInfo['branch_name']

    t_workpath = workpath_prefix+"/"+t_rela_path
    if(False == os.path.isdir(t_workpath)):
        print("WORK_PATH %s isn't dir: store_name(%s)!"%(t_workpath, t_store_name))
        return None
    
    os.chdir(t_workpath)
    print('WorkPath: %s'%(t_workpath))    
    if(os.path.exists('./.git') == False):
        print('WORK_PATH %s is not (.git): store_name(%s)'%(t_workpath, t_store_name))
        return None
    
    t_dc_data['store_name']=t_store_name
    t_dc_data['Relative_path']=t_rela_path
    t_dc_data['branch_name'] = t_branch
    t_dc_data['different']=False

    t_list = []
    t_master_data = {}
    t_cmd = 'git switch '+t_branch
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)
    t_cmd = 'git log -1 --format=\"%H %cI\"'
    print('CMD: %s'%(t_cmd))
    hVer = os.popen(t_cmd).read().strip('\r\n')
    print('hVer: %s'%(hVer))       
    hashVal,verDate=hVer.split(' ')
    t_master_data['hashVal'] = hashVal
    t_master_data['verDate'] = verDate.split('+')[0]
    t_list.append(t_master_data)

    t_usedbranch_data = {}
    t_cmd_1 = 'git switch '+store_used_branch
    print('CMD_1: %s'%(t_cmd_1))
    os.system(t_cmd_1)
    t_cmd_1 = 'git log -1 --format=\"%H %cI\"'
    print('CMD_1: %s'%(t_cmd_1))
    hVer = os.popen(t_cmd_1).read().strip('\r\n')
    print('hVer_1: %s'%(hVer))
    hashVal_br,verDate_br=hVer.split(' ')
    t_usedbranch_data['hashVal'] = hashVal_br
    t_usedbranch_data['verDate'] = verDate_br.split('+')[0]
    t_list.append(t_usedbranch_data)

    if(hashVal == hashVal_br):
        t_dc_data['different']=True

    t_dc_data['hash_verinfo'] = t_list
    os.chdir(cfgData.GetCurCwd())
    return t_dc_data

def Import_Versions(publibs, curlibs):
    ret_list_data = []

    cur_lt_data = curlibs.GetImportLibsLists4Mode()
    pub_dc_data = publibs.GetPubImportlibs4Mode()

    for tnode in cur_lt_data:
        temp_list = []
        t_pub_vreinfo = {}
        t_cur_verinfo = {}

        temp_dict = tnode.copy()
        temp_dict['different'] = False
        tStoreName = temp_dict['store_name']
        t_pub_vreinfo['hashVal'] = pub_dc_data[tStoreName][0]
        t_pub_vreinfo['verDate'] = pub_dc_data[tStoreName][1]
        temp_list.append(t_pub_vreinfo)
        t_cur_verinfo['hashVal'] = temp_dict['hashVal']
        t_cur_verinfo['verDate'] = temp_dict['vreDate']
        temp_list.append(t_cur_verinfo)

        if(t_pub_vreinfo['hashVal'] == t_cur_verinfo['hashVal'] and \
            t_pub_vreinfo['verDate'] == t_cur_verinfo['verDate']):
            temp_dict['different'] = True

        temp_dict['hash_verinfo'] = temp_list

        ret_list_data.append(temp_dict)

    return ret_list_data   

def git_clone_update_print(tidx, lib_dict_data):
    t_store_name = lib_dict_data['store_name']
    t_br_name = lib_dict_data['branch_name']
    t_relative_path = lib_dict_data['Relative_path']
    t_git_url = lib_dict_data['git_url']

    print('[%-2d]  %-20s%-20s%-40s    %s'%(tidx, t_store_name, t_br_name, \
            t_relative_path, t_git_url))

def git_display_fmt(printListData):
    idx = 0 
    try:
        for tdata in printListData:
            idx += 1
            tstore = tdata['store_name']
            tmaster_hash = tdata['hash_verinfo'][0]['hashVal']
            tmaster_date = tdata['hash_verinfo'][0]['verDate']
            tbranch_hash = tdata['hash_verinfo'][1]['hashVal']
            tbranch_date = tdata['hash_verinfo'][1]['verDate']
            tdiff=' '
            if (False == tdata['different']):
                tdiff='*'
                print('\033[1;31m [%-2d]%-20s  <%s>  %s %s  |  %s %s \033[0m'%(idx, tstore, tdiff, tmaster_hash, \
                    tmaster_date, tbranch_hash, tbranch_date))
            else:
                print(' [%-2d]%-20s  <%s>  %s %s  |  %s %s'%(idx, tstore, tdiff, tmaster_hash, \
                    tmaster_date, tbranch_hash, tbranch_date))
    except Exception as e:
        print('git_display_fmt() called failure:', e)
        return
     
def git_switchUpdate_ver(cfgData, workpath_prefix, datainfo):
    t_rela_path = datainfo['Relative_path']
    t_store_name = datainfo['store_name']
    t_branch = datainfo['branch_name']

    t_workpath = workpath_prefix+"/"+t_rela_path
    if(False == os.path.isdir(t_workpath)):
        print("WORK_PATH %s isn't dir: store_name(%s)!"%(t_workpath, t_store_name))
        return None
 
    os.chdir(t_workpath)
    print('WorkPath: %s'%(t_workpath)) 
    if(os.path.exists('./.git') == False):
        print('WORK_PATH %s is not (.git): store_name(%s)'%(t_workpath, t_store_name))
        return None

    tmaster_hash = datainfo['hash_verinfo'][0]['hashVal']    
    tbranch_hash = datainfo['hash_verinfo'][1]['hashVal']    

    t_cmd = 'git log -1 --pretty=\'oneline\''
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    t_cmd = 'git switch '+t_branch
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    t_cmd = 'git log -1 --pretty=\'oneline\''
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    t_cmd = 'git branch -d '+store_used_branch
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    t_cmd = 'git switch -c '+store_used_branch+' '+tmaster_hash
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    t_cmd = 'git log -1 --pretty=\'oneline\''
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    print('SW_UPDATE: [%s] %s -> %s'%(t_store_name, tbranch_hash, tmaster_hash))
    os.chdir(cfgData.GetCurCwd())

def _export_proc_one_data(cfgData, workpath_prefix, gitInfo):
    t_dc_data = copy.deepcopy(gitInfo)

    t_rela_path = gitInfo['Relative_path']
    t_store_name = gitInfo['store_name']
    t_workpath = workpath_prefix+"/"+t_rela_path
    if(False == os.path.isdir(t_workpath)):
        print("WORK_PATH %s isn't dir: store_name(%s)!"%(t_workpath, t_store_name))
        return None
    
    os.chdir(t_workpath)
    print('WorkPath: %s'%(t_workpath))
    if(os.path.exists('./.git') == False):
        print('WORK_PATH %s is not (.git): store_name(%s)'%(t_workpath, t_store_name))
        return None

    t_cmd = 'git branch --show-current'
    print('CMD: %s'%(t_cmd))
    temp_br = os.popen(t_cmd).read().strip('\r\n')
    if(temp_br != store_used_branch):
        print('current branch is %s: not %s'%(temp_br, store_used_branch))        
        return None
    
    t_cmd_1 = 'git log -1 --format=\"%H %cI\"'
    print('CMD_1: %s'%(t_cmd_1))
    hVer = os.popen(t_cmd_1).read().strip('\r\n')
    print('hVer_1: %s'%(hVer))
    hashVal_br,verDate_br=hVer.split(' ')

    t_dc_data['hashVal'] = hashVal_br
    t_dc_data['vreDate'] = verDate_br.split('+')[0]

    os.chdir(cfgData.GetCurCwd())
    return t_dc_data

def git_export_cur_verinfo(cfgData):
    t_export_dict = {}

    dict_workpath = cfgData.GetWorkPath()
    t_workpath_prefix = dict_workpath.get('gitpath', './')
    if(t_workpath_prefix is None):
        print('Work Path Prefix is None!!!')
        return
    
    cfgData.SetCurLibsMode('Plug Libs')
    t_pluglibs = cfgData.GetLibsLists4Mode()
    t_export_list = []
    for tdata in t_pluglibs:
        retval = _export_proc_one_data(cfgData, t_workpath_prefix, tdata)
        if(retval is None):
            continue
        
        t_export_list.append(retval)
    t_export_dict['plug_lib'] = t_export_list

    cfgData.SetCurLibsMode('Open Libs')
    t_pluglibs = cfgData.GetLibsLists4Mode()
    t_export_list = []
    for tdata in t_pluglibs:
        retval = _export_proc_one_data(cfgData, t_workpath_prefix, tdata)
        if(retval is None):
            continue
        
        t_export_list.append(retval)
    t_export_dict['open_lib'] = t_export_list

    cfgData.SetCurLibsMode('Device Image')
    t_pluglibs = cfgData.GetLibsLists4Mode()
    t_export_list = []
    for tdata in t_pluglibs:
        retval = _export_proc_one_data(cfgData, t_workpath_prefix, tdata)
        if(retval is None):
            continue

        t_export_list.append(retval)
    t_export_dict['device_image'] = t_export_list

    fp = open(export_curver, 'w')
    json.dump(t_export_dict, fp)
    fp.close()

def git_export_appoint_lib(dcNode):
    t_curcwd = os.getcwd()
    t_relative_path = dcNode['Relative_path']
    t_br_name = dcNode['branch_name']
    t_giturl = dcNode['git_url']
    t_git_hashVal = dcNode['hashVal']

    if(len(import_workpath)>0):
        print("chaneg t_curcwd:%s->%s"%(t_curcwd,import_workpath))
        t_curcwd = import_workpath

    t_workpath = t_curcwd+"/"+t_relative_path
    if(False == os.path.isdir(t_workpath)): 
        print("mkdir -p "+t_workpath)       
        os.system("mkdir -p "+t_workpath)

    os.chdir(t_workpath)
    if(os.path.exists('./.git') == True):
        print('git_export_appoint_lib [%s] called failure: .git is exists!'%(dcNode['store_name']))
        return

    t_cmd = 'git clone -b '+t_br_name+' '+t_giturl+' '+t_workpath
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    t_cmd = 'git switch -c '+store_used_branch+' '+t_git_hashVal+';'
    t_cmd += 'git branch -a'
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    os.chdir(t_curcwd)

def input_set_gitpath(cfg_path_dict):
    print('config path [%s]'%(cfg_path_dict.get("gitpath","")))
    print('Input set git work path: ')
    t_data = input('> ')
    return t_data

def menu_01_01_cb_01(cfgData):
    t_setdata = cfgData.GetWorkPath()
    retval = input_set_gitpath(t_setdata)
    if(retval is not None and len(retval)>2):
        cfgData.SetWorkPath(retval)
        cfgData.PrintCfgData()
    else:
        print('Input data invalid!!!')
    return True

def comm_2_3_001_cb_temp(cfgData, listsData):
    t_openlibs = ['boost','cmd-executor','curl','dhcpcd', 'e2fsprogs', 'fdk-aac', 'ffmpeg', \
                    'flite', 'fmt', 'haveged', 'iptables', 'libevent', 'libfreetype', \
                    'libgif', 'libiconv', 'libjpeg', 'libpng', 'librsgfwb', 'libsqlite', \
                    'mdadm', 'mxml', 'ncnn', 'net-snmp', 'ntfs', 'opencv', 'openssl', 'paho.mqtt.c', \
                    'parted', 'protobuf', 'rapidjson', 'rapidxml', 'securec', 'smartmontools', \
                    'ssh', 'tinyxml', 'wpa_supplicant', 'zbar', 'zlib']
    
    for tnode in t_openlibs:
        itemData = {}

        itemData['store_name'] = tnode
        itemData['branch_name'] = 'master'
        itemData['Relative_path'] = 'git/8.2.4/open_lib/'+tnode
        itemData['git_url'] = 'git@git.raysharp.cn:platform/release/opensource/'+tnode+'.git'

        print(itemData)
        listsData.append(itemData)
        cfgData.SetLibsLists4Mode(listsData)

    return True

def comm_2_3_001_cb(cfgData, listsData):
    itemData = {}
    tStore = input('Input Store Name: > ')
    tbranch_name = input('Input Branch Name: > ')
    tpath_name = input('Input Relative path(git/8.2.x): > ')
    tgiturl = input('Input Git Url Address: > ')

    itemData['store_name'] = tStore
    itemData['branch_name'] = tbranch_name
    itemData['Relative_path'] = tpath_name
    itemData['git_url'] = tgiturl    

    listsData.append(itemData)
    cfgData.SetLibsLists4Mode(listsData)
    return True

def comm_2_3_002_cb(cfgData, listsData):
    if(listsData is None or 0 == len(listsData)):
        print('No data!!!!')
        return
    idx = 0
    for tdata in listsData:
        #print('[%d] -> <%s>'%(idx+1, str(listsData[idx])))
        git_clone_update_print(idx+1, tdata)
        idx+=1
    ival = input('Input index: > ')
    try:
        idx = int(ival)
        if(idx>0 and idx<=len(listsData)):
            del listsData[idx-1]
            cfgData.SetLibsLists4Mode(listsData)
        else:
            print('invalid [%d] index!!!'%(idx))
            
    except:
        print('Delete list item failure!!!')

def comm_2_3_003_cb(cfgData, listsData):
    if(listsData is None or 0 == len(listsData)):
        print('No data!!!!')
        return
    
    idx = 0
    for tdata in listsData:
        #print('[%d] -> <%s>'%(idx+1, str(listsData[idx])))
        git_clone_update_print(idx+1, listsData[idx])
        idx+=1
    print('[all] -> Clone or Update all plug libs data')

    ival = input('Input index: > ')
    try:
        idx = int(ival)
        if(idx>0 and idx<=len(listsData)):
            print(listsData[idx-1])
            git_CloneOrUpdate_libs(cfgData, listsData[idx-1])
        else:
            print('invalid [%d] index!!!'%(idx))            
    except:
        if('all' == ival):
            for tdata in listsData:
                print(tdata)
                git_CloneOrUpdate_libs(cfgData, tdata)
        else:
            print('Git Clone or Update list item failure!!!')  

def comm_2_3_004_cb(cfgData, listsData):
    if(listsData is None or 0 == len(listsData)):
        print('No data!!!!')
        return
    
    dict_workpath = cfgData.GetWorkPath()
    t_workpath_prefix = dict_workpath.get('gitpath', './')
    if(t_workpath_prefix is None):
        print('Work Path Prefix is None!!!')
        return
    
    t_lt_data = []
    for tdata in listsData:
        t_dc_data = None

        t_dc_data = git_VersionInfo(cfgData, t_workpath_prefix, tdata)
        if(t_dc_data is not None):
            t_lt_data.append(t_dc_data)
    
    print('\033[1;31m {0: >55}{1: >55} \033[0m'.format('--        --','--        --'))
    git_display_fmt(t_lt_data)
    ival = input('input > ')
    try:
        datainfo = t_lt_data[int(ival)-1]
        if(False == datainfo['different']):
            print(datainfo)
            git_switchUpdate_ver(cfgData, t_workpath_prefix, datainfo)
        else:
            print('Same version without update!')
    except Exception as e:
        print('Synchronize Versions failure: ', e)

def comm_2_3_menu(dlist_type, cfgData):
    #menu_23 = {'1':'Add one item','2':'Del one item','3':'Synchronize versions','4':'Back Previous'}
    menu_23 = {'1':'Add One Item','2':'Del One Item','3':'Git Clone/Update Store',
               '4':'Synchronize Versions', '5':'Back Previous'}
    menu_23_cb = {'1':comm_2_3_001_cb,'2':comm_2_3_002_cb,'3':comm_2_3_003_cb,
                  '4':comm_2_3_004_cb}
    
    cfgData.SetCurLibsMode(dlist_type)        
    download_list = cfgData.GetLibsLists4Mode()
    while True:
        print_red('Operation ****[%s]****'%(dlist_type))
        #for key in menu_23:
        #    print('[%s]: <%s>'%(key,menu_23[key]))
        menu_comm_display(menu_23)

        try:
            ival = input('input> ')
            if(ival == '5'):
                break
            menu_23_cb[ival]
        except Exception as e:
            print('input error data: ', e)
            continue

        menu_23_cb[ival](cfgData, download_list)
   
    cfgData.SetCurLibsMode('')
    return download_list

def menu_01_01_cb_02(cfgData):
    comm_2_3_menu("Open Libs", cfgData)
    return True

def menu_01_01_cb_03(cfgData):
    comm_2_3_menu('Plug Libs', cfgData)
    #cfgData.PrintCfgData()
    return True

def menu_01_01_cb_04(cfgData):
    comm_2_3_menu('Device Image', cfgData)
    return True

def menu_01_01_cb_05(cfgData):
    git_export_cur_verinfo(cfgData)
    return True

def menu_01_01_cb_06(cfgData):    
    cfgData.SaveData()
    print('Save Config Data Success!')
    return True

def menu_01_01_cb_07(cfgData):
    cp_file_list = ['git_tools.py','store_cfg.json','store_hashVer.json', 'public']
    tworkpath = cfgData.GetCurCwd() + '/.gitIpcCode'
    #tbranchpath = 'IpcNormal'
    tbranchpath = push_branchpath
    tverpath = 'main/pulComVersion'
    if(False == os.path.isdir(tworkpath)):
        os.system('mkdir -p '+tworkpath)

    temp_dir = tworkpath+'/'+tbranchpath+'/.git'
    if(False == os.path.exists(temp_dir)):
        os.chdir(tworkpath)
        t_cmd = 'git clone -b ' + push_branchname + ' ' + clone_curl + ' ' + \
                tworkpath + '/' + tbranchpath
        print('CMD: %s'%(t_cmd))
        os.system(t_cmd)
        os.chdir(cfgData.GetCurCwd())

    t_cmd = 'cp -vfr '
    for tnode in cp_file_list:
        t_cmd += tnode+' '
    t_cmd += tworkpath+'/'+tbranchpath+'/main/pulComVersion/'
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    os.chdir(tworkpath+'/'+tbranchpath)
    t_cmd = 'git pull;git log -1 --format=\"%H %cI\"'
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    t_cmd = 'git status;git add --all;git status'
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    t_cmd = 'git commit -m \'update openlibs and pluglibs to git\';git push'
    print('CMD: %s'%(t_cmd))
    os.system(t_cmd)

    os.chdir(cfgData.GetCurCwd())
    return True

def menu_01_01_cb_08(cfgData):
    return False

def menu_01_cb_01():
    menu_01_01 = {'1':'Set Git Work Path','2':'Option Open Libs','3':'Option IpcPlug Libs', '4':'Option Device Image', \
                '5':'Export Current VerData','6':'Save Cfg Param', '7':'Push VerData GitIpcCode', \
                '8':'Back Previous'}
    dict_m_01_01_funcb = {'1':menu_01_01_cb_01,'2':menu_01_01_cb_02,'3':menu_01_01_cb_03, '4': menu_01_01_cb_04, \
                  '5':menu_01_01_cb_05,'6':menu_01_01_cb_06, '7':menu_01_01_cb_07, \
                    '8':menu_01_01_cb_08, 'b':menu_01_01_cb_08}
    
    cfg_data = CfgDataManage(store_cfg_json)
    #cfg_data.PrintCfgData()
    while True:
        menu_comm_display(menu_01_01)
        try:
            ival = input('input > ')
            dict_m_01_01_funcb[ival]
        except Exception as e:
            print('input error data: ', e)
            continue

        ret = dict_m_01_01_funcb[ival](cfg_data)
        if(ret == False):
            break

    #cfg_data.PrintCfgData()
    return True

def menu_01_02_cb_common(publibs, curlibs):
    t_lt_verdata = Import_Versions(publibs, curlibs)
    print('\033[1;31m {0: >60}{1: >55} \033[0m'.format('--Public      --','--Import      --'))
    git_display_fmt(t_lt_verdata)

    tidx = 0
    try:
        ival = input('input > ')
        tidx = int(ival)-1
        t_lt_verdata[tidx]    
    except Exception as e:
        print('input error data: ', e)
        return True
    
    print(t_lt_verdata[tidx])
    git_export_appoint_lib(t_lt_verdata[tidx])
    return True

def menu_01_02_cb_01(publibs, curlibs):
    publibs.SetImportCurLibsMode('Open Libs')
    curlibs.SetImportCurLibsMode('Open Libs')

    ret = menu_01_02_cb_common(publibs, curlibs)

    publibs.SetImportCurLibsMode('')
    curlibs.SetImportCurLibsMode('')
    return ret

def menu_01_02_cb_02(publibs, curlibs):
    publibs.SetImportCurLibsMode('Plug Libs')
    curlibs.SetImportCurLibsMode('Plug Libs')

    ret = menu_01_02_cb_common(publibs, curlibs)

    publibs.SetImportCurLibsMode('')
    curlibs.SetImportCurLibsMode('')
    return ret    

def menu_01_02_cb_03(publibs, curlibs):
    publibs.SetImportCurLibsMode('Device Image')
    curlibs.SetImportCurLibsMode('Device Image')

    ret = menu_01_02_cb_common(publibs, curlibs)

    publibs.SetImportCurLibsMode('')
    curlibs.SetImportCurLibsMode('')
    return ret 

def menu_01_02_cb_04(ublibs, curlibs):
    return False

def menu_01_cb_02():
    menu_01_02 = {'1':'Git Appoint OpenLibs','2':'Git Appoint PlugLibs', '3':'Git Device Image', \
        '4': 'Back Previous'}
    dict_m_01_02_funcb= {'1':menu_01_02_cb_01, '2':menu_01_02_cb_02, '3':menu_01_02_cb_03, '4':menu_01_02_cb_04, \
                         'b':menu_01_02_cb_04}
    
    pub_libs = ImportAppointLibs(import_public)
    cur_libs = ImportAppointLibs(export_curver)

    while True:
        menu_comm_display(menu_01_02)
        try:
            ival = input('input > ')
            dict_m_01_02_funcb[ival]
        except Exception as e:
            print('input error data: ', e)
            continue

        ret = dict_m_01_02_funcb[ival](pub_libs, cur_libs)
        if(ret == False):
            break

    return True

def menu_01_cb_03():
    return False

def main():
    menu_01 = {'1':'Git Clone/Update Libs','2':'Git Import Libs', '3':'Quit'}
    dict_m_01_funcb = {'1':menu_01_cb_01,'2':menu_01_cb_02,'3':menu_01_cb_03, \
                        'quit':menu_01_cb_03,'exit':menu_01_cb_03}

    while True:
        menu_comm_display(menu_01)
        try:
            ival = input('input > ')
            dict_m_01_funcb[ival]
        except Exception as e:
            print('input error data: ', e)
            continue

        ret = dict_m_01_funcb[ival]()
        if(ret == False):
            break

if __name__=='__main__':
    main()
