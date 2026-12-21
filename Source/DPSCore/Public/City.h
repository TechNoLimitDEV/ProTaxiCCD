#pragma once
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <algorithm>
namespace dps {
struct Point {
    double x=0,z=0;
    Point operator+(Point b)const{return {x+b.x,z+b.z};}
    Point operator-(Point b)const{return {x-b.x,z-b.z};}
    Point operator*(double k)const{return {x*k,z*k};}
    double length()const{return std::hypot(x,z);}
    Point unit()const{return *this*(1/std::max(.000001,length()));}
    Point right()const{return {-z,x};}
};
using Line=std::vector<Point>;
struct Block {long long id=0; double h=0; std::string source; Line edge;};
struct Pin {char kind;Point p;std::string title;};
struct City {
    std::vector<Block> blocks;
    std::vector<Line> roads;
    std::vector<Pin> pins;
    Line axis; double length=0;
    std::vector<double> stations;
    bool read(std::istream& input) {
        *this=City{};
        std::string row;
        while(std::getline(input,row)){
            std::istringstream file(row);char type;
            if(!(file>>type))continue;
            Point p; Block b;
            if(type=='S'||type=='D'||type=='E'){
                if(!(file>>p.x>>p.z))return false;
                std::string name;std::getline(file,name);pins.push_back({type,p,name});continue;
            }
            if(type=='B' && !(file>>b.id>>b.h>>b.source))return false;
            while(file>>p.x>>p.z)b.edge.push_back(p);
            if(type=='P')axis=b.edge;
            if(type=='B' && b.edge.size()>=4)blocks.push_back(b);
            if(type=='R' && b.edge.size()>1)roads.push_back(b.edge);
        }
        for(size_t i=0;i<axis.size();++i){
            if(i) length+=(axis[i]-axis[i-1]).length();
            stations.push_back(length);
        }
        return axis.size()>=2 && length>500 && !blocks.empty();
    }
    Point at(double s,double offset=0)const{
        auto j=std::upper_bound(stations.begin(),stations.end(),s)-stations.begin();
        size_t i=std::clamp<size_t>(j,1,axis.size()-1);
        Point d=(axis[i]-axis[i-1]).unit();
        return axis[i-1]+d*(s-stations[i-1])+d.right()*offset;
    }
    double nearest(Point p)const{
        double best=1e20,s=0;
        for(size_t i=1;i<axis.size();i++){
            auto a=axis[i-1],d=(axis[i]-a).unit(),r=p-a;
            double n=std::clamp(r.x*d.x+r.z*d.z,0.,stations[i]-stations[i-1]);
            double e=(r-d*n).length();
            if(e<best){best=e;s=stations[i-1]+n;}
        }
        return s;
    }
};
}
