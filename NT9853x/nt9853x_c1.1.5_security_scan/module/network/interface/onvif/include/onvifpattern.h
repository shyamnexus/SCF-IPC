#ifndef _RS_ONVIFPATTERN_H_
#define _RS_ONVIFPATTERN_H_
#include <string>
class OnvifPattern
{
public:
	OnvifPattern(){ for(int i = 0;i < 4; i++){	IsPatternStaue[i] = 0;} }
	~OnvifPattern(){}
	//static OnvifPattern* Instance();
	static OnvifPattern* Instance() { static OnvifPattern s_obj; return &s_obj; }
	int ParsePatternXml(const std::string &xmlObject,std::string type);
	std::string GenerateGetPatternsXml(std::string type,std::string body);
	int HandlePattern(std::string type,int PatternNum);

	int IsPatternStaue[4];
private:
	//static OnvifPattern *m_pInstance;

};

#endif

