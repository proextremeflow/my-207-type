#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

namespace Harbor
{
struct Shore
{
    double x,y,toX,toY;
};
struct Coast
{
    // Bins of northings keep hull and echo tests local. All coordinates in metres.
    double west=0,south=0,east=0,north=0;
    std::vector<Shore> edges,trail;
    std::vector<std::vector<int>> bands;
    int band(double x) const
    {
        return static_cast<int>(std::floor((x-south)/128.0));
    }
    int count(int k) const
    {
        return k<0 || k>=int(bands.size()) ? 0 : int(bands[k].size());
    }
    const Shore& edge(int k,int i) const { return edges[bands[k][i]]; }
    bool load(const std::uint8_t* data,int bytes)
    {
        *this=Coast{};
        if (!data || bytes<20 || data[0]!='N' || data[1]!='A' || data[2]!='V' || data[3]!='2') return false;
        int offset=4;
        auto read=[&](){
            int value=data[offset]+256*data[offset+1];
            offset+=2;
            return value<32768 ? value : value-65536;
        };
        const int lines=read();
        if (lines<3 || read()!=0) return false;
        const int points=read();
        if (points<2 || read()!=0 || 20+8*lines+4*points!=bytes) return false;
        west=read(); south=read(); east=read(); north=read();
        if (west>=east || south>=north) return false;
        bands.resize(band(north)+1);
        for (int i=0;i<lines;++i)
        {
            Shore p{double(read()),double(read()),double(read()),double(read())};
            if (p.x<south || p.x>north || p.toX<south || p.toX>north ||
                p.y<west || p.y>east || p.toY<west || p.toY>east) return false;
            edges.push_back(p);
            for (int j=band(std::fmin(p.x,p.toX));j<=band(std::fmax(p.x,p.toX));++j)
                bands[j].push_back(i);
        }
        double x=read(), y=read();
        for (int i=1;i<points;++i)
        {
            const double a=read(), b=read();
            trail.push_back({x,y,a,b});
            x=a; y=b;
        }
        return true;
    }
};
}
