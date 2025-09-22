#include "dome_common.h"

float AngleToRad(const float &angle)
{
    return angle * PI / 180.0;
}

float RadToAngle(const float &rad)
{
    return rad * 180.0 / PI;
}

void noInitReturn(const string &funcname)
{
#ifdef OPEN_NOINITRETURN_PRINTF
    DOMEDEBUG(DBG_LEVE_ERR, "This <%s> interface no init!!", funcname.c_str());
#endif
    return;
}


void SphToCart(float panRad, float tiltRad, float r, float &x, float &y, float &z)
{
    // std::valarray<float> v1 = {panRad, tiltRad};
    // std::valarray<float> v2 = std::sin(v1);
    // std::valarray<float> v3 = std::cos(v1);

    // x = r * v3[0] * v3[1];
    // y = r * v2[0] * v3[1];
    // z = r * v2[1];

    x = r * std::cos(panRad) * std::cos(tiltRad);
    y = r * std::sin(panRad) * std::cos(tiltRad);
    z = r * std::sin(tiltRad);
}


void CartToSph(float x, float y, float z, float &panRad, float &tiltRad, float &r)
{
    r = std::sqrt(std::pow(x, 2) + std::pow(y, 2) + std::pow(z, 2));
    panRad = std::atan2(y, x);
    tiltRad = std::asin(z / r);
}


Vector3f CoordinateTransform(Vector3f vec3f, const Vector3f& vec3fMove, float rotateX, float rotateY, float rotateZ)
{
    
    // DEBUG("rotate(x, y, z)=(%f %f %f)", rotateX, rotateY, rotateZ);
    
    vec3f += vec3fMove;
    
    Matrix3f mat3f;
    mat3f.InitRotateTransform(rotateX, rotateY, rotateZ);
    vec3f = mat3f * vec3f;
    return vec3f;
}

void ScreenToCart(int x, int y, float fAngleH, float fAngleV, Vector3f &vec3f, float pPosRadh, float pPosRadv)
{
    const float param = 1.05;                           

    float fieldRadH = AngleToRad(fAngleH)*param;         
    float fieldRadV = AngleToRad(fAngleV)*param;         
    float panCurRad = pPosRadh;  
    float tiltCurRad = pPosRadv; 
    float panTmp{0}, tiltTmp{0}, rTmp{0};

    // DEBUG("(panCurRad, tiltCurRad)=(%f, %f)", panCurRad, tiltCurRad);
    // DEBUG("(fieldRadH, fieldRadV)=(%f, %f)", fieldRadH, fieldRadV);

    
    float fx = x - SCREENWIDTH / 2;
    float fy = y - SCREENHEIGHT / 2;
    auto yscale = (SCREENWIDTH/SCREENHEIGHT)/(std::tan(fieldRadH / 2)/std::tan(fieldRadV / 2));     
    fy *= yscale;
    auto h = (SCREENWIDTH / 2) / std::tan(fieldRadH / 2);
    auto r = (SCREENWIDTH / 2) / std::sin(fieldRadH / 2);

    
    vec3f = Vector3f(fx, fy, -h);

    
    
    CartToSph(vec3f.x, vec3f.y, vec3f.z, panTmp, tiltTmp, rTmp);    
    tiltTmp = -(PI/2 - fieldRadH * sqrt(fx*fx + fy*fy) / SCREENWIDTH);  
    SphToCart(panTmp, tiltTmp, r, vec3f.x, vec3f.y, vec3f.z);

    
    // vec3f = CoordinateTransform(Vector3f(x, y, 0), Vector3f(0, 0, -r), 0, 0, 0);
    vec3f = CoordinateTransform(vec3f, Vector3f(0, 0, 0), -(tiltCurRad + PI / 2), 0, 0);
    vec3f = CoordinateTransform(vec3f, Vector3f(0, 0, 0), 0, 0, -(panCurRad - PI / 2));
    
    // DEBUG("xp=%f yp=%f zp=%f", vec3f.x, vec3f.y, vec3f.z);
}

const char *changePrint(DOME_OPERA_CTRL_CMD_E &type)
{
    switch (type)
    {
    case DOME_OPERA_PTZCTR_UP:
        return " ";
        break;
    case DOME_OPERA_PTZCTR_DOWN:
        return " ";
        break;
    case DOME_OPERA_PTZCTR_LEFT:
        return " ";
        break;
    case DOME_OPERA_PTZCTR_RIGHT:
        return " ";
        break;
    case DOME_OPERA_PTZCTR_LEFTUP:
        return "  ";
        break;
    case DOME_OPERA_PTZCTR_LEFTDOWN:
        return "  ";
        break;
    case DOME_OPERA_PTZCTR_RIGHTUP:
        return "  ";
        break;
    case DOME_OPERA_PTZCTR_RIGHTDOWN:
        return "  ";
        break;
    default:
        break;
    }
    return "  ";
}

namespace domeglobal
{
	//void msleep_for(auto ms)
	void msleep_for(unsigned int ms)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        //usleep(ms * 1000);
    }

	void secsleep_for(unsigned int sec)
    {
        std::this_thread::sleep_for(std::chrono::seconds(sec));
        //usleep(ms * 1000);
    }
}
