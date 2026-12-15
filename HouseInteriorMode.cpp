#include "HouseInteriorMode.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
    constexpr int kCanvasWidth = 1280;
    constexpr int kCanvasHeight = 720;
    constexpr int kFurniturePageSize = 6;
    constexpr int kFurniturePageCount = kHouseFurnitureCount / kFurniturePageSize;
    constexpr int kMaxInteriorPlacements = 64;

    COLORREF C(BYTE r, BYTE g, BYTE b) { return RGB(r,g,b); }

    RECT ExitBounds() { return RECT{ 1084, 61, 1236, 108 }; }
    RECT ToolbarBounds() { return RECT{ 16, 560, 1264, 711 }; }
    RECT TabBounds(int tab)
    {
        const int left = 29 + tab * 151;
        return RECT{ left, 570, left + 140, 603 };
    }
    RECT SlotBounds(int slot)
    {
        const int left = 24 + slot * 205;
        return RECT{ left, 610, left + 195, 699 };
    }
    RECT PreviousPageBounds() { return RECT{ 1080, 570, 1121, 603 }; }
    RECT NextPageBounds() { return RECT{ 1190, 570, 1231, 603 }; }
    RECT PageTextBounds() { return RECT{ 1124, 572, 1186, 601 }; }
    RECT PickUpBounds() { return RECT{ 926, 570, 1068, 603 }; }

    bool InsideRect(int x, int y, RECT r)
    {
        return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
    }

    void Fill(HDC dc, int left, int top, int right, int bottom, COLORREF color)
    {
        RECT r{ left, top, right, bottom };
        SetDCBrushColor(dc,color);
        FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    }

    void Frame(HDC dc, int left, int top, int right, int bottom, COLORREF color, int width = 1)
    {
        HPEN pen = CreatePen(PS_SOLID,width,color);
        HGDIOBJ oldPen = SelectObject(dc,pen);
        HGDIOBJ oldBrush = SelectObject(dc,GetStockObject(NULL_BRUSH));
        Rectangle(dc,left,top,right,bottom);
        SelectObject(dc,oldBrush);
        SelectObject(dc,oldPen);
        DeleteObject(pen);
    }

    void Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width = 1)
    {
        HPEN pen = CreatePen(PS_SOLID,width,color);
        HGDIOBJ oldPen = SelectObject(dc,pen);
        MoveToEx(dc,x1,y1,nullptr);
        LineTo(dc,x2,y2);
        SelectObject(dc,oldPen);
        DeleteObject(pen);
    }

    void EllipseFill(HDC dc, int left, int top, int right, int bottom, COLORREF fill, COLORREF edge)
    {
        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID,1,edge);
        HGDIOBJ oldBrush = SelectObject(dc,brush);
        HGDIOBJ oldPen = SelectObject(dc,pen);
        Ellipse(dc,left,top,right,bottom);
        SelectObject(dc,oldPen);
        SelectObject(dc,oldBrush);
        DeleteObject(pen);
        DeleteObject(brush);
    }

    void RoundBox(HDC dc, RECT r, COLORREF fill, COLORREF edge, int radius = 9, int width = 1)
    {
        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID,width,edge);
        HGDIOBJ oldBrush = SelectObject(dc,brush);
        HGDIOBJ oldPen = SelectObject(dc,pen);
        RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
        SelectObject(dc,oldPen);
        SelectObject(dc,oldBrush);
        DeleteObject(pen);
        DeleteObject(brush);
    }

    void RoundBox(HDC dc, int left, int top, int right, int bottom,
        COLORREF fill, COLORREF edge, int radius = 9, int width = 1)
    {
        RoundBox(dc,RECT{left,top,right,bottom},fill,edge,radius,width);
    }

    void Text(HDC dc, const wchar_t* value, RECT r, int size, int weight, COLORREF color,
        UINT format = DT_SINGLELINE | DT_VCENTER | DT_LEFT)
    {
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,color);
        HFONT font = CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH | FF_DONTCARE,L"Malgun Gothic");
        HGDIOBJ oldFont = SelectObject(dc,font);
        DrawTextW(dc,value,-1,&r,format);
        SelectObject(dc,oldFont);
        DeleteObject(font);
    }

    void Pixel(HDC dc, int x, int y, int size, COLORREF color)
    {
        Fill(dc,x,y,x+size,y+size,color);
    }

    void DrawWoodDoor(HDC dc, int x, int y)
    {
        Fill(dc,x-50,y-64,x+50,y+7,C(50,43,39));
        Fill(dc,x-43,y-57,x+43,y+5,C(127,83,54));
        for (int plank=0;plank<5;++plank)
        {
            const int px=x-38+plank*16;
            Line(dc,px,y-53,px,y+1,C(157,109,69),2);
        }
        Frame(dc,x-46,y-60,x+46,y+5,C(225,187,126),3);
        EllipseFill(dc,x+28,y-25,x+36,y-17,C(246,207,120),C(99,73,49));
        Fill(dc,x-64,y+5,x+64,y+14,C(76,57,42));
    }

    void DrawWindow(HDC dc, int x, int y)
    {
        Fill(dc,x-95,y-61,x+95,y+61,C(66,51,40));
        Fill(dc,x-84,y-50,x+84,y+50,C(118,190,204));
        Fill(dc,x-81,y-2,x+81,y+47,C(40,121,142));
        Fill(dc,x-79,y-44,x+79,y-10,C(161,216,218));
        Line(dc,x-79,y+3,x+78,y+3,C(215,233,204),3);
        Line(dc,x-79,y+23,x+78,y+23,C(146,209,197),2);
        Fill(dc,x-8,y-50,x+8,y+50,C(133,89,55));
        Fill(dc,x-84,y-5,x+84,y+7,C(133,89,55));
        Frame(dc,x-95,y-61,x+95,y+61,C(235,194,129),7);
        Fill(dc,x-104,y+58,x+104,y+73,C(117,77,50));
        Fill(dc,x-95,y+54,x+95,y+60,C(228,190,130));
    }

    void DrawWallpaper(HDC dc, int itemIndex)
    {
        const HomeDecorItem* style = itemIndex >= 18 && itemIndex <= 21 ? &kHomeDecorItems[itemIndex] : nullptr;
        const COLORREF base = style ? style->mainColor : C(210,190,150);
        const COLORREF trim = style ? style->trimColor : C(237,217,175);
        const COLORREF pattern = style ? style->patternColor : C(117,157,142);
        Fill(dc,145,112,1135,258,C(46,42,38));
        Fill(dc,154,120,1126,253,base);
        for(int x=164;x<1120;x+=72)
        {
            Fill(dc,x,128,x+3,205,trim);
            if(style && style->pattern==1)
            {
                EllipseFill(dc,x+17,143,x+29,155,pattern,C(109,85,69));
                Pixel(dc,x+20,159,5,trim);
                Pixel(dc,x+28,165,4,pattern);
            }
            else if(style && style->pattern==2)
            {
                Line(dc,x+12,149,x+45,149,pattern,2);
                Line(dc,x+21,160,x+54,160,trim,2);
                Line(dc,x+9,172,x+41,172,pattern,1);
            }
            else if(style && style->pattern==3)
            {
                for(int d=0;d<4;++d)
                    Pixel(dc,x+15+d*12,143+(d%2)*13,5,pattern);
            }
            else
            {
                Line(dc,x+17,147,x+52,158,pattern,2);
                Line(dc,x+17,163,x+52,174,trim,2);
            }
        }
        Fill(dc,154,204,1126,255,trim);
        Fill(dc,154,211,1126,250,base);
        for(int x=160;x<1125;x+=118)
        {
            Line(dc,x,214,x,250,trim,2);
            Line(dc,x+7,218,x+100,218,pattern,1);
        }
        DrawWindow(dc,398,166);
        Fill(dc,154,253,1126,267,C(105,72,49));
        Fill(dc,154,253,1126,258,C(236,198,133));
    }

    void DrawFloor(HDC dc, int itemIndex)
    {
        const HomeDecorItem* style = itemIndex >= 22 && itemIndex <= 25 ? &kHomeDecorItems[itemIndex] : nullptr;
        const COLORREF base = style ? style->mainColor : C(143,105,69);
        const COLORREF seam = style ? style->trimColor : C(197,153,101);
        const COLORREF accent = style ? style->patternColor : C(107,73,50);
        Fill(dc,145,267,1135,557,C(55,45,37));
        Fill(dc,154,267,1126,557,base);
        const int pattern = style ? style->pattern : 0;
        if(pattern==1)
        {
            for(int y=267;y<557;y+=49)
            {
                for(int x=154;x<1126;x+=72)
                {
                    Fill(dc,x+2,y+2,x+70,y+47,((x/72+y/49)%2)?base:RGB(
                        std::min(255,GetRValue(base)+8),std::min(255,GetGValue(base)+8),std::min(255,GetBValue(base)+8)));
                    Frame(dc,x+2,y+2,x+70,y+47,seam,1);
                }
            }
        }
        else if(pattern==2)
        {
            for(int y=267;y<557;y+=50)
            {
                for(int x=154+(y/50%2)*36;x<1126;x+=72)
                {
                    POINT tile[]={{x,y+24},{x+34,y},{x+68,y+24},{x+34,y+48}};
                    HBRUSH brush=CreateSolidBrush(base);
                    HPEN pen=CreatePen(PS_SOLID,2,seam);
                    HGDIOBJ oldBrush=SelectObject(dc,brush); HGDIOBJ oldPen=SelectObject(dc,pen);
                    Polygon(dc,tile,4);
                    SelectObject(dc,oldPen); SelectObject(dc,oldBrush); DeleteObject(pen); DeleteObject(brush);
                    Pixel(dc,x+31,y+21,5,accent);
                }
            }
        }
        else
        {
            for(int y=267,row=0;y<557;y+=39,++row)
            {
                Fill(dc,154,y,1126,y+2,seam);
                const int offset=(row%2)*45;
                for(int x=154+offset;x<1126;x+=90)
                {
                    Line(dc,x,y+3,x,y+38,seam,1);
                    if(pattern==3)
                    {
                        Line(dc,x+15,y+12,x+52,y+12,accent,1);
                        Line(dc,x+30,y+23,x+67,y+23,accent,1);
                    }
                }
            }
        }
        for(int y=274;y<553;y+=96)
            Line(dc,155,y,1125,y,C(255,223,170),1);
        Fill(dc,145,551,1135,565,C(87,61,44));
        Fill(dc,154,551,1126,557,C(215,172,112));
    }

    RECT FurnitureBounds(int itemIndex,int x,int y)
    {
        int halfWidth=40,halfHeight=28;
        switch(kHomeDecorItems[itemIndex].kind)
        {
        case HomeDecorKind::Bed: halfWidth=75; halfHeight=39; break;
        case HomeDecorKind::Chair: halfWidth=32; halfHeight=31; break;
        case HomeDecorKind::Rug: halfWidth=88; halfHeight=38; break;
        case HomeDecorKind::Wardrobe: halfWidth=42; halfHeight=57; break;
        case HomeDecorKind::Lamp: halfWidth=29; halfHeight=39; break;
        case HomeDecorKind::Aquarium: halfWidth=61; halfHeight=38; break;
        case HomeDecorKind::Table: halfWidth=50; halfHeight=37; break;
        case HomeDecorKind::WallArt: halfWidth=65; halfHeight=35; break;
        case HomeDecorKind::Curtain: halfWidth=73; halfHeight=47; break;
        default: break;
        }
        return RECT{x-halfWidth,y-halfHeight,x+halfWidth,y+halfHeight};
    }

    void DrawPlacedItem(HDC dc,const HouseInteriorMode::Placement& placement,bool selected)
    {
        const HomeDecorItem& item=kHomeDecorItems[placement.itemIndex];
        const int x=placement.x, y=placement.y;
        RECT bounds=FurnitureBounds(placement.itemIndex,x,y);
        EllipseFill(dc,bounds.left+5,bounds.bottom-4,bounds.right-2,bounds.bottom+11,C(67,55,43),C(67,55,43));
        switch(item.kind)
        {
        case HomeDecorKind::Bed:
            Fill(dc,x-67,y-32,x+67,y+32,item.mainColor); Frame(dc,x-67,y-32,x+67,y+32,item.trimColor,4);
            Fill(dc,x-61,y-3,x+61,y+27,item.patternColor);
            Fill(dc,x-59,y-25,x-21,y-5,item.trimColor); Frame(dc,x-62,y-28,x-18,y-2,C(100,76,51),2);
            for(int i=0;i<5;++i) Line(dc,x-12+i*17,y+1,x-12+i*17,y+23,item.mainColor,2);
            Fill(dc,x-75,y+23,x-63,y+41,item.trimColor); Fill(dc,x+63,y+23,x+75,y+41,item.trimColor);
            break;
        case HomeDecorKind::Chair:
            Fill(dc,x-25,y-28,x+25,y+7,item.mainColor); Frame(dc,x-25,y-28,x+25,y+7,item.trimColor,3);
            Fill(dc,x-34,y+4,x+34,y+21,item.trimColor); Fill(dc,x-29,y+19,x-19,y+34,item.mainColor);
            Fill(dc,x+19,y+19,x+29,y+34,item.mainColor); Fill(dc,x-31,y-22,x-24,y+16,item.trimColor);
            for(int i=0;i<3;++i) Line(dc,x-12+i*12,y-22,x-12+i*12,y-2,item.patternColor,2);
            break;
        case HomeDecorKind::Rug:
            EllipseFill(dc,x-85,y-31,x+85,y+31,item.mainColor,item.trimColor);
            EllipseFill(dc,x-72,y-23,x+72,y+23,item.mainColor,item.patternColor);
            for(int i=0;i<7;++i) Pixel(dc,x-54+i*18,y-3+(i%2)*9,7,item.patternColor);
            break;
        case HomeDecorKind::Wardrobe:
            Fill(dc,x-35,y-52,x+35,y+48,item.mainColor); Frame(dc,x-35,y-52,x+35,y+48,item.trimColor,4);
            Line(dc,x,y-48,x,y+43,item.patternColor,2);
            Fill(dc,x-8,y-5,x-4,y+1,item.trimColor); Fill(dc,x+4,y-5,x+8,y+1,item.trimColor);
            for(int i=0;i<4;++i) Line(dc,x-27,y-39+i*18,x-5,y-39+i*18,item.patternColor,1);
            break;
        case HomeDecorKind::Lamp:
        {
            EllipseFill(dc,x-24,y-14,x+24,y+15,C(255,226,154),C(218,173,97));
            Fill(dc,x-5,y-17,x+5,y+21,item.trimColor); Fill(dc,x-25,y+18,x+25,y+27,item.mainColor);
            POINT lampShade[]={{x-23,y-23},{x+23,y-23},{x+15,y-2},{x-15,y-2}};
            { HBRUSH brush=CreateSolidBrush(item.mainColor); HPEN pen=CreatePen(PS_SOLID,2,item.trimColor);
              HGDIOBJ ob=SelectObject(dc,brush); HGDIOBJ op=SelectObject(dc,pen); Polygon(dc,lampShade,4);
              SelectObject(dc,op); SelectObject(dc,ob); DeleteObject(pen); DeleteObject(brush); }
            Pixel(dc,x-8,y-17,5,item.patternColor); Pixel(dc,x+5,y-11,5,item.patternColor);
            break;
        }
        case HomeDecorKind::Aquarium:
        {
            Fill(dc,x-56,y-31,x+56,y+27,C(39,103,124)); Frame(dc,x-56,y-31,x+56,y+27,item.trimColor,4);
            Fill(dc,x-51,y-1,x+51,y+22,item.mainColor); Fill(dc,x-51,y-4,x+51,y+1,item.patternColor);
            Fill(dc,x-40,y+17,x-27,y+23,C(164,145,98)); Fill(dc,x+28,y+15,x+43,y+23,C(164,145,98));
            EllipseFill(dc,x-26,y-1,x+23,y+16,item.patternColor,C(45,78,77));
            POINT fishTail[]={{x+21,y+7},{x+34,y-1},{x+34,y+15}};
            { HBRUSH brush=CreateSolidBrush(item.patternColor); HPEN pen=CreatePen(PS_SOLID,1,C(45,78,77));
              HGDIOBJ ob=SelectObject(dc,brush); HGDIOBJ op=SelectObject(dc,pen); Polygon(dc,fishTail,3);
              SelectObject(dc,op); SelectObject(dc,ob); DeleteObject(pen); DeleteObject(brush); }
            Line(dc,x-43,y-20,x-12,y-20,C(217,238,221),2);
            break;
        }
        case HomeDecorKind::Table:
            Fill(dc,x-36,y-2,x-24,y+33,item.trimColor); Fill(dc,x+24,y-2,x+36,y+33,item.trimColor);
            Fill(dc,x-45,y-8,x+45,y+4,item.mainColor); Frame(dc,x-45,y-8,x+45,y+4,item.trimColor,3);
            for(int i=0;i<4;++i) Line(dc,x-34,y-5+i*3,x+34,y-5+i*3,item.patternColor,1);
            Pixel(dc,x-8,y-20,8,item.patternColor); Pixel(dc,x+12,y-17,6,item.trimColor);
            break;
        case HomeDecorKind::WallArt:
            Fill(dc,x-59,y-29,x+59,y+29,item.trimColor); Frame(dc,x-59,y-29,x+59,y+29,item.patternColor,3);
            Fill(dc,x-48,y-20,x+48,y+20,item.mainColor);
            EllipseFill(dc,x-24,y-13,x+25,y+14,item.patternColor,item.trimColor);
            Line(dc,x-18,y+2,x+21,y+2,item.mainColor,2);
            Pixel(dc,x+33,y-12,7,item.trimColor); Pixel(dc,x-31,y+10,5,item.trimColor);
            break;
        case HomeDecorKind::Curtain:
            Fill(dc,x-64,y-36,x+64,y-29,item.trimColor);
            Fill(dc,x-57,y-27,x-14,y+39,item.mainColor); Fill(dc,x+14,y-27,x+57,y+39,item.mainColor);
            Frame(dc,x-57,y-27,x-14,y+39,item.trimColor,2); Frame(dc,x+14,y-27,x+57,y+39,item.trimColor,2);
            for(int i=0;i<3;++i){ Pixel(dc,x-49+i*12,y-14+(i%2)*12,5,item.patternColor); Pixel(dc,x+19+i*12,y+2+(i%2)*10,5,item.patternColor); }
            break;
        default: break;
        }
        if(selected)
        {
            HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
            HPEN pen=CreatePen(PS_DOT,2,C(255,225,132)); HGDIOBJ oldPen=SelectObject(dc,pen);
            Rectangle(dc,bounds.left-5,bounds.top-5,bounds.right+5,bounds.bottom+5);
            SelectObject(dc,oldPen); SelectObject(dc,oldBrush); DeleteObject(pen);
        }
    }

    void DrawPlayer(HDC dc)
    {
        const int x=640,y=530;
        EllipseFill(dc,x-23,y+10,x+24,y+19,C(63,51,43),C(63,51,43));
        Fill(dc,x-13,y-1,x-2,y+13,C(61,53,47)); Fill(dc,x+3,y-1,x+14,y+13,C(61,53,47));
        Fill(dc,x-22,y-39,x+22,y+2,C(62,119,139));
        Fill(dc,x-8,y-38,x+8,y+1,C(237,218,172));
        Fill(dc,x-26,y-34,x-21,y-12,C(224,171,126)); Fill(dc,x+21,y-34,x+26,y-12,C(224,171,126));
        Fill(dc,x-16,y-66,x+16,y-39,C(228,178,132));
        Fill(dc,x-19,y-68,x+18,y-58,C(72,52,43));
        Pixel(dc,x-8,y-54,3,C(48,47,43)); Pixel(dc,x+7,y-54,3,C(48,47,43));
    }

    void DrawFishIcon(HDC dc,int x,int y,COLORREF color);

    void DrawFurnitureIcon(HDC dc,const HomeDecorItem& item,RECT r)
    {
        const int cx=(r.left+r.right)/2, cy=(r.top+r.bottom)/2;
        Fill(dc,r.left,r.top,r.right,r.bottom,C(62,72,61));
        switch(item.kind)
        {
        case HomeDecorKind::Wallpaper:
            Fill(dc,r.left+6,r.top+5,r.right-6,r.bottom-5,item.mainColor);
            for(int x=r.left+15;x<r.right-10;x+=20) Line(dc,x,r.top+9,x,r.bottom-10,item.trimColor,2);
            Pixel(dc,cx,cy,8,item.patternColor); break;
        case HomeDecorKind::Flooring:
            Fill(dc,r.left+6,r.top+5,r.right-6,r.bottom-5,item.mainColor);
            for(int y=r.top+12;y<r.bottom-5;y+=12) Line(dc,r.left+7,y,r.right-7,y,item.trimColor,2);
            for(int x=r.left+18;x<r.right-6;x+=27) Line(dc,x,r.top+6,x,r.bottom-6,item.patternColor,1);
            break;
        case HomeDecorKind::Bed:
            Fill(dc,cx-30,cy-12,cx+30,cy+15,item.mainColor); Frame(dc,cx-30,cy-12,cx+30,cy+15,item.trimColor,2); Fill(dc,cx-26,cy,cx+26,cy+12,item.patternColor); break;
        case HomeDecorKind::Chair:
            Fill(dc,cx-17,cy-16,cx+17,cy+3,item.mainColor); Fill(dc,cx-21,cy+2,cx+21,cy+11,item.trimColor); break;
        case HomeDecorKind::Rug:
            EllipseFill(dc,cx-32,cy-13,cx+32,cy+13,item.mainColor,item.trimColor); Line(dc,cx-24,cy,cx+24,cy,item.patternColor,2); break;
        case HomeDecorKind::Wardrobe:
            Fill(dc,cx-17,cy-19,cx+17,cy+18,item.mainColor); Frame(dc,cx-17,cy-19,cx+17,cy+18,item.trimColor,2); Line(dc,cx,cy-17,cx,cy+16,item.patternColor,1); break;
        case HomeDecorKind::Lamp:
            EllipseFill(dc,cx-17,cy-14,cx+17,cy+9,C(255,221,148),C(207,171,103)); Fill(dc,cx-13,cy-8,cx+13,cy+2,item.mainColor); break;
        case HomeDecorKind::Aquarium:
            Fill(dc,cx-28,cy-15,cx+28,cy+15,C(42,109,128)); Frame(dc,cx-28,cy-15,cx+28,cy+15,item.trimColor,2); Line(dc,cx-18,cy,cx+16,cy,item.patternColor,3); break;
        case HomeDecorKind::Table:
            Fill(dc,cx-23,cy-7,cx+23,cy+2,item.mainColor); Frame(dc,cx-23,cy-7,cx+23,cy+2,item.trimColor,1); break;
        case HomeDecorKind::WallArt:
            Fill(dc,cx-23,cy-14,cx+23,cy+14,item.trimColor); Frame(dc,cx-23,cy-14,cx+23,cy+14,item.patternColor,2); DrawFishIcon(dc,cx-15,cy-8,item.mainColor); break;
        case HomeDecorKind::Curtain:
            Fill(dc,cx-27,cy-14,cx-5,cy+15,item.mainColor); Fill(dc,cx+5,cy-14,cx+27,cy+15,item.mainColor); Line(dc,cx-31,cy-17,cx+31,cy-17,item.trimColor,3); break;
        }
        Frame(dc,r.left,r.top,r.right,r.bottom,C(112,128,103),1);
    }

    void DrawFishIcon(HDC dc,int x,int y,COLORREF color)
    {
        POINT fish[]={{x,y+8},{x+12,y},{x+30,y+3},{x+38,y+9},{x+28,y+16},{x+12,y+17}};
        HBRUSH brush=CreateSolidBrush(color); HPEN pen=CreatePen(PS_SOLID,1,C(42,62,58));
        HGDIOBJ oldBrush=SelectObject(dc,brush); HGDIOBJ oldPen=SelectObject(dc,pen); Polygon(dc,fish,6);
        SelectObject(dc,oldPen); SelectObject(dc,oldBrush); DeleteObject(pen); DeleteObject(brush);
    }

    void DrawRoom(HDC dc,const HouseInteriorMode::Placement* placements,int placementCount,
        int selectedPlacement,int wallpaperItem,int flooringItem,float time)
    {
        Fill(dc,0,0,kCanvasWidth,kCanvasHeight,C(24,36,37));
        for(int i=0;i<38;++i)
            Pixel(dc,(i*173+71)%kCanvasWidth,(i*83+29)%kCanvasHeight,2+(i%3),i%4?C(56,70,61):C(115,101,70));
        RoundBox(dc,90,55,1190,577,C(31,42,39),C(128,105,73),13,1);
        RoundBox(dc,106,68,1174,571,C(60,48,39),C(224,184,122),12,2);
        DrawWallpaper(dc,wallpaperItem);
        DrawFloor(dc,flooringItem);
        DrawWoodDoor(dc,640,552);

        // A small wall shelf, framed chart and the window make the cabin read as a fisher's home.
        Fill(dc,838,180,1070,193,C(116,77,49));
        Fill(dc,844,168,1064,181,C(173,127,77));
        for(int i=0;i<4;++i)
        {
            Fill(dc,854+i*50,141,891+i*50,167,i%2?C(87,130,120):C(170,125,78));
            Frame(dc,854+i*50,141,891+i*50,167,C(84,62,45),1);
        }
        Fill(dc,918,198,1000,228,C(87,65,47));
        Frame(dc,918,198,1000,228,C(211,177,122),2);
        Line(dc,930,219,988,207,C(140,190,181),2);
        EllipseFill(dc,953,205,976,218,C(97,145,155),C(45,73,76));

        int order[kMaxInteriorPlacements]{};
        for(int i=0;i<placementCount;++i) order[i]=i;
        for(int i=1;i<placementCount;++i)
        {
            const int current=order[i];
            int j=i-1;
            while(j>=0 && placements[order[j]].y>placements[current].y)
            { order[j+1]=order[j]; --j; }
            order[j+1]=current;
        }
        for(int i=0;i<placementCount;++i)
            DrawPlacedItem(dc,placements[order[i]],selectedPlacement==order[i]);
        DrawPlayer(dc);

        RoundBox(dc,487,574,793,607,C(52,67,56),C(163,148,105),9,1);
        RECT houseLabel{494,576,786,605};
        Text(dc,L"물비늘섬 · 나의 집",houseLabel,15,FW_BOLD,C(255,226,173),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        RECT exit=ExitBounds();
        RoundBox(dc,exit.left+2,exit.top+3,exit.right+2,exit.bottom+3,C(31,41,39),C(31,41,39),9,1);
        RoundBox(dc,exit.left,exit.top,exit.right,exit.bottom,C(109,78,48),C(233,195,132),9,2);
        Text(dc,L"문 밖으로",exit,15,FW_BOLD,C(255,235,194),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        (void)time;
    }

    void DrawToolbar(HDC dc,HouseInteriorMode::Tab tab,int page,int selectedItem,int movingPlacement,
        int wallpaperItem,int flooringItem,const HouseInteriorMode::Placement* placements,
        int placementCount,const int* owned,const wchar_t* status)
    {
        (void)placements; (void)placementCount;
        RoundBox(dc,ToolbarBounds(),C(37,53,49),C(225,188,126),12,2);
        const wchar_t* tabNames[]={L"가구 배치",L"벽지",L"바닥재"};
        for(int i=0;i<3;++i)
        {
            const RECT r=TabBounds(i);
            const bool active=static_cast<int>(tab)==i;
            RoundBox(dc,r.left,r.top,r.right,r.bottom,active?C(111,85,49):C(57,72,59),
                active?C(242,207,132):C(132,148,115),8,active?2:1);
            Text(dc,tabNames[i],r,13,FW_BOLD,active?C(255,233,187):C(203,213,184),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        }
        RECT statusRect{ 490,570,910,603 };
        Text(dc,status,statusRect,12,FW_BOLD,C(255,225,160),DT_SINGLELINE|DT_VCENTER|DT_CENTER);

        if(tab==HouseInteriorMode::Tab::Furniture)
        {
            RoundBox(dc,PreviousPageBounds(),C(63,75,60),C(151,161,119),7,1);
            Text(dc,L"‹",PreviousPageBounds(),21,FW_BOLD,C(255,229,177),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            wchar_t pageText[24]{}; wsprintfW(pageText,L"%d / %d",page+1,kFurniturePageCount);
            Text(dc,pageText,PageTextBounds(),12,FW_BOLD,C(224,220,190),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            RoundBox(dc,NextPageBounds(),C(63,75,60),C(151,161,119),7,1);
            Text(dc,L"›",NextPageBounds(),21,FW_BOLD,C(255,229,177),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            if(movingPlacement>=0)
            {
                RoundBox(dc,PickUpBounds(),C(81,71,48),C(212,180,121),7,1);
                Text(dc,L"가구 수납",PickUpBounds(),12,FW_BOLD,C(255,230,180),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            }
        }
        for(int slot=0;slot<kFurniturePageSize;++slot)
        {
            const RECT bounds=SlotBounds(slot);
            int itemIndex=-1;
            if(tab==HouseInteriorMode::Tab::Furniture)
                itemIndex=page*kFurniturePageSize+slot;
            else if(tab==HouseInteriorMode::Tab::Wallpaper && slot>0 && slot<=4)
                itemIndex=17+slot;
            else if(tab==HouseInteriorMode::Tab::Flooring && slot>0 && slot<=4)
                itemIndex=21+slot;
            const bool defaultChoice=(tab!=HouseInteriorMode::Tab::Furniture && slot==0);
            const bool validItem=itemIndex>=0 && itemIndex<kHomeDecorItemCount;
            bool ownedItem=defaultChoice;
            if(validItem)
                ownedItem=owned[itemIndex]>0;
            if(!validItem && !defaultChoice)
            {
                RoundBox(dc,bounds.left,bounds.top,bounds.right,bounds.bottom,C(45,58,52),C(76,91,74),8,1);
                continue;
            }
            const HomeDecorItem* item=validItem?&kHomeDecorItems[itemIndex]:nullptr;
            const bool styleSelected=tab==HouseInteriorMode::Tab::Wallpaper
                ? (defaultChoice?wallpaperItem<0:itemIndex==wallpaperItem)
                : (tab==HouseInteriorMode::Tab::Flooring && (defaultChoice?flooringItem<0:itemIndex==flooringItem));
            RoundBox(dc,bounds.left,bounds.top,bounds.right,bounds.bottom,
                ownedItem?C(58,72,59):C(47,58,53),
                styleSelected?C(249,210,128):(ownedItem?C(135,152,115):C(87,101,82)),8,styleSelected?2:1);
            if(item)
                DrawFurnitureIcon(dc,*item,RECT{bounds.left+6,bounds.top+5,bounds.left+65,bounds.bottom-28});
            else
            {
                const HomeDecorItem temp{L"기본",L"기본",L"",L"",0,
                    tab==HouseInteriorMode::Tab::Wallpaper?HomeDecorKind::Wallpaper:HomeDecorKind::Flooring,
                    tab==HouseInteriorMode::Tab::Wallpaper?C(210,190,150):C(143,105,69),
                    tab==HouseInteriorMode::Tab::Wallpaper?C(237,217,175):C(197,153,101),
                    tab==HouseInteriorMode::Tab::Wallpaper?C(117,157,142):C(107,73,50),0};
                DrawFurnitureIcon(dc,temp,RECT{bounds.left+6,bounds.top+5,bounds.left+65,bounds.bottom-28});
            }
            RECT name{bounds.left+72,bounds.top+6,bounds.right-5,bounds.top+34};
            const wchar_t* displayName=item?item->name:(tab==HouseInteriorMode::Tab::Wallpaper?L"기본 벽지":L"기본 바닥");
            Text(dc,displayName,name,12,FW_BOLD,ownedItem?C(250,232,194):C(159,171,148),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            RECT count{bounds.left+72,bounds.top+39,bounds.right-5,bounds.bottom-5};
            wchar_t countText[48]{};
            if(tab==HouseInteriorMode::Tab::Furniture)
            {
                int placed=0;
                for(int p=0;p<placementCount;++p) if(placements[p].itemIndex==itemIndex) ++placed;
                wsprintfW(countText,L"보유 %d  ·  배치 %d",ownedItem?owned[itemIndex]:0,placed);
            }
            else if(defaultChoice)
                wsprintfW(countText,L"클릭해 기본 스타일 적용");
            else if(ownedItem)
                wsprintfW(countText,L"클릭해 적용  ·  보유 %d",owned[itemIndex]);
            else
                wsprintfW(countText,L"상점에서 구매 필요");
            Text(dc,countText,count,10,FW_NORMAL,ownedItem?C(213,219,190):C(158,170,148),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            if(tab==HouseInteriorMode::Tab::Furniture && selectedItem==itemIndex)
                Frame(dc,bounds.left+2,bounds.top+2,bounds.right-2,bounds.bottom-2,C(251,211,131),2);
        }
    }
}

const HomeDecorItem kHomeDecorItems[kHomeDecorItemCount] = {
    { L"침대", L"햇살 자작나무", L"크림색 리넨과 밝은 나무 프레임", L"침실", 520, HomeDecorKind::Bed, RGB(202,160,105), RGB(238,218,176), RGB(130,164,148), 0 },
    { L"침대", L"밤바다 물결", L"남색 파도무늬 이불과 황동 장식", L"침실", 690, HomeDecorKind::Bed, RGB(74,88,119), RGB(221,184,117), RGB(93,159,177), 1 },
    { L"의자", L"솔바람 원목", L"단단한 소나무로 만든 등받이 의자", L"가구", 145, HomeDecorKind::Chair, RGB(169,119,72), RGB(229,183,114), RGB(111,76,49), 0 },
    { L"의자", L"청록 격자", L"청록색 쿠션과 작은 체크무늬", L"가구", 215, HomeDecorKind::Chair, RGB(57,132,131), RGB(232,207,157), RGB(239,222,182), 1 },
    { L"러그", L"산호 정원", L"산호빛 테두리에 꽃무늬를 놓았어요", L"바닥 장식", 185, HomeDecorKind::Rug, RGB(178,101,88), RGB(235,207,158), RGB(244,178,139), 2 },
    { L"러그", L"푸른 여울", L"짙은 바다색에 은빛 물결무늬", L"바닥 장식", 260, HomeDecorKind::Rug, RGB(44,101,128), RGB(197,224,207), RGB(109,193,191), 1 },
    { L"옷장", L"맑은 참나무", L"부드러운 나뭇결과 둥근 손잡이", L"수납", 390, HomeDecorKind::Wardrobe, RGB(184,135,82), RGB(237,197,127), RGB(125,83,51), 0 },
    { L"옷장", L"등대지기 남색", L"짙은 남색 칠과 황동 손잡이", L"수납", 485, HomeDecorKind::Wardrobe, RGB(59,76,105), RGB(222,181,110), RGB(100,139,154), 2 },
    { L"램프", L"황동 선박등", L"따뜻한 빛을 내는 작은 선실 등불", L"조명", 205, HomeDecorKind::Lamp, RGB(205,151,68), RGB(246,218,140), RGB(255,239,177), 0 },
    { L"램프", L"등대 유리등", L"유백색 유리와 청록 금속 받침", L"조명", 335, HomeDecorKind::Lamp, RGB(90,160,163), RGB(222,203,155), RGB(255,234,173), 1 },
    { L"수족관", L"강물 유리 수조", L"작은 수초와 강돌을 담은 탁상 수조", L"낚시 장식", 620, HomeDecorKind::Aquarium, RGB(73,145,159), RGB(209,224,194), RGB(133,204,190), 0 },
    { L"수족관", L"산호빛 모자이크", L"산호 조각 테두리와 푸른 물빛", L"낚시 장식", 790, HomeDecorKind::Aquarium, RGB(52,125,154), RGB(224,158,127), RGB(245,203,144), 2 },
    { L"탁자", L"둥근 떡갈나무", L"따뜻한 나무색의 낮은 원형 탁자", L"가구", 275, HomeDecorKind::Table, RGB(154,101,60), RGB(219,162,94), RGB(103,70,48), 0 },
    { L"탁자", L"파도 유리 상판", L"반투명한 청록 상판에 물결 결", L"가구", 420, HomeDecorKind::Table, RGB(67,139,145), RGB(230,206,157), RGB(144,211,201), 1 },
    { L"벽시계", L"고래 꼬리 시계", L"고래 꼬리 추와 둥근 나무 테두리", L"벽 장식", 310, HomeDecorKind::WallArt, RGB(103,128,139), RGB(231,198,132), RGB(61,78,96), 2 },
    { L"물고기 액자", L"은빛 송어", L"은빛 비늘을 픽셀 그림으로 담았어요", L"벽 장식", 365, HomeDecorKind::WallArt, RGB(115,161,165), RGB(228,191,124), RGB(218,232,204), 0 },
    { L"커튼", L"봄꽃 자수", L"연한 천 위에 작은 꽃을 수놓았어요", L"창문 장식", 175, HomeDecorKind::Curtain, RGB(180,123,138), RGB(238,210,171), RGB(247,207,127), 1 },
    { L"커튼", L"겨울 서리", L"하늘빛 천에 눈꽃 무늬를 놓았어요", L"창문 장식", 235, HomeDecorKind::Curtain, RGB(116,158,177), RGB(226,237,229), RGB(246,249,228), 2 },
    { L"벽지", L"해풍 잔물결", L"따뜻한 모래빛 바탕에 잔물결 무늬", L"벽지", 280, HomeDecorKind::Wallpaper, RGB(213,191,151), RGB(240,220,178), RGB(126,171,159), 0 },
    { L"벽지", L"산호꽃 정원", L"크림색 바탕에 산호빛 꽃을 놓았어요", L"벽지", 420, HomeDecorKind::Wallpaper, RGB(227,201,179), RGB(245,224,194), RGB(194,117,117), 1 },
    { L"벽지", L"등대의 밤", L"짙은 청록과 황동빛 점별 무늬", L"벽지", 510, HomeDecorKind::Wallpaper, RGB(73,105,105), RGB(143,173,155), RGB(230,193,122), 2 },
    { L"벽지", L"눈꽃 자수", L"겨울 하늘빛 바탕과 눈꽃 장식", L"벽지", 470, HomeDecorKind::Wallpaper, RGB(169,198,202), RGB(224,237,225), RGB(255,248,220), 3 },
    { L"바닥재", L"햇살 오크 마루", L"밝은 참나무 판자를 촘촘히 깔았어요", L"바닥재", 320, HomeDecorKind::Flooring, RGB(160,119,77), RGB(211,170,116), RGB(112,77,48), 0 },
    { L"바닥재", L"청회색 돌타일", L"바닷바람에 닳은 푸른 돌 타일", L"바닥재", 440, HomeDecorKind::Flooring, RGB(105,137,139), RGB(176,195,180), RGB(67,99,108), 1 },
    { L"바닥재", L"바다 유리 모자이크", L"청록 유리조각을 엮은 물결 바닥", L"바닥재", 620, HomeDecorKind::Flooring, RGB(64,132,137), RGB(145,202,190), RGB(39,92,108), 2 },
    { L"바닥재", L"단풍나무 마루", L"붉은 단풍결이 살아 있는 나무 바닥", L"바닥재", 390, HomeDecorKind::Flooring, RGB(158,91,58), RGB(213,144,88), RGB(99,59,43), 3 }
};

void HouseInteriorMode::Enter()
{
    open_ = true;
    pointerOnControl_ = false;
    tab_ = Tab::Furniture;
    furniturePage_ = 0;
    selectedItem_ = -1;
    movingPlacement_ = -1;
    statusText_ = L"가구를 고른 뒤 방 안을 클릭해 원하는 곳에 놓으세요.";
}

HouseInteriorMode::Snapshot HouseInteriorMode::CaptureSnapshot() const
{
    Snapshot snapshot{};
    snapshot.open= open_;
    snapshot.elapsedSeconds=elapsedSeconds_;
    snapshot.wallpaperItem=wallpaperItem_;
    snapshot.flooringItem=flooringItem_;
    snapshot.placementCount=placementCount_;
    for(int i=0;i<placementCount_ && i<kMaxPlacements;++i)
        snapshot.placements[i]=placements_[i];
    return snapshot;
}

void HouseInteriorMode::RestoreSnapshot(const Snapshot& snapshot)
{
    Reset();
    elapsedSeconds_=snapshot.elapsedSeconds;
    wallpaperItem_=snapshot.wallpaperItem>=18 && snapshot.wallpaperItem<=21?snapshot.wallpaperItem:-1;
    flooringItem_=snapshot.flooringItem>=22 && snapshot.flooringItem<=25?snapshot.flooringItem:-1;
    const int count=std::clamp(snapshot.placementCount,0,kMaxPlacements);
    for(int i=0;i<count;++i)
    {
        const Placement& placement=snapshot.placements[i];
        if(placement.itemIndex<0 || placement.itemIndex>=kHouseFurnitureCount ||
            !CanPlaceAt(placement.itemIndex,placement.x,placement.y) ||
            PlacementOverlaps(placement.itemIndex,placement.x,placement.y))
            continue;
        placements_[placementCount_++]=placement;
    }
    open_=snapshot.open;
    pointerOnControl_=false;
    selectedItem_=-1;
    movingPlacement_=-1;
    tab_=Tab::Furniture;
    statusText_=L"저장된 집 배치와 인테리어를 불러왔어요.";
}

void HouseInteriorMode::Reset()
{
    Close();
    elapsedSeconds_=0.0f;
    furniturePage_=0;
    wallpaperItem_=-1;
    flooringItem_=-1;
    placementCount_=0;
    tab_=Tab::Furniture;
    statusText_=L"가구를 고른 뒤 방 안을 클릭해 원하는 곳에 놓으세요.";
}

void HouseInteriorMode::Close()
{
    open_ = false;
    pointerOnControl_ = false;
    selectedItem_ = -1;
    movingPlacement_ = -1;
}

void HouseInteriorMode::Update(float deltaSeconds)
{
    elapsedSeconds_ += deltaSeconds;
}

int HouseInteriorMode::PlacedCount(int itemIndex) const
{
    int count=0;
    for(int i=0;i<placementCount_;++i)
        if(placements_[i].itemIndex==itemIndex) ++count;
    return count;
}

int HouseInteriorMode::FindPlacementAt(int x,int y) const
{
    for(int i=placementCount_-1;i>=0;--i)
    {
        const RECT r=FurnitureBounds(placements_[i].itemIndex,placements_[i].x,placements_[i].y);
        if(InsideRect(x,y,RECT{r.left-8,r.top-8,r.right+8,r.bottom+8}))
            return i;
    }
    return -1;
}

bool HouseInteriorMode::CanPlaceAt(int itemIndex,int x,int y) const
{
    if(itemIndex<0 || itemIndex>=kHouseFurnitureCount)
        return false;
    const HomeDecorKind kind=kHomeDecorItems[itemIndex].kind;
    if(kind==HomeDecorKind::WallArt || kind==HomeDecorKind::Curtain)
        return x>=225 && x<=1055 && y>=132 && y<=232;
    return x>=245 && x<=1035 && y>=300 && y<=520;
}

bool HouseInteriorMode::PlacementOverlaps(int itemIndex,int x,int y,int ignoredPlacement) const
{
    const HomeDecorKind kind=kHomeDecorItems[itemIndex].kind;
    for(int i=0;i<placementCount_;++i)
    {
        if(i==ignoredPlacement) continue;
        const HomeDecorKind otherKind=kHomeDecorItems[placements_[i].itemIndex].kind;
        if(kind==HomeDecorKind::Rug || otherKind==HomeDecorKind::Rug)
            continue;
        const RECT a=FurnitureBounds(itemIndex,x,y);
        const RECT b=FurnitureBounds(placements_[i].itemIndex,placements_[i].x,placements_[i].y);
        if(a.left<b.right && a.right>b.left && a.top<b.bottom && a.bottom>b.top)
            return true;
    }
    return false;
}

void HouseInteriorMode::RemovePlacement(int index)
{
    if(index<0 || index>=placementCount_) return;
    for(int i=index;i<placementCount_-1;++i) placements_[i]=placements_[i+1];
    --placementCount_;
}

bool HouseInteriorMode::ToCanvas(int clientX,int clientY,int clientWidth,int clientHeight,int& canvasX,int& canvasY) const
{
    if(clientWidth<=0 || clientHeight<=0) return false;
    const float scale=std::min(clientWidth/static_cast<float>(kCanvasWidth),clientHeight/static_cast<float>(kCanvasHeight));
    const int viewWidth=static_cast<int>(kCanvasWidth*scale), viewHeight=static_cast<int>(kCanvasHeight*scale);
    const int offsetX=(clientWidth-viewWidth)/2, offsetY=(clientHeight-viewHeight)/2;
    if(clientX<offsetX || clientY<offsetY || clientX>=offsetX+viewWidth || clientY>=offsetY+viewHeight) return false;
    canvasX=static_cast<int>((clientX-offsetX)/scale);
    canvasY=static_cast<int>((clientY-offsetY)/scale);
    return true;
}

void HouseInteriorMode::HandleMouseMove(int clientX,int clientY,int clientWidth,int clientHeight)
{
    int x=0,y=0;
    if(!open_ || !ToCanvas(clientX,clientY,clientWidth,clientHeight,x,y))
    { pointerOnControl_=false; return; }
    pointerOnControl_=InsideRect(x,y,ExitBounds()) || InsideRect(x,y,ToolbarBounds()) ||
        (tab_==Tab::Furniture && (InsideRect(x,y,PreviousPageBounds()) || InsideRect(x,y,NextPageBounds()) ||
            (movingPlacement_>=0 && InsideRect(x,y,PickUpBounds())))) || FindPlacementAt(x,y)>=0 ||
        selectedItem_>=0 || movingPlacement_>=0;
}

void HouseInteriorMode::HandleMouseClick(int clientX,int clientY,int clientWidth,int clientHeight,const int* ownedItems)
{
    int x=0,y=0;
    if(!open_ || !ToCanvas(clientX,clientY,clientWidth,clientHeight,x,y)) return;
    if(InsideRect(x,y,ExitBounds()) || InsideRect(x,y,RECT{586,525,694,568}))
    { Close(); return; }

    for(int tab=0;tab<3;++tab)
    {
        if(!InsideRect(x,y,TabBounds(tab))) continue;
        tab_=static_cast<Tab>(tab);
        selectedItem_=-1;
        movingPlacement_=-1;
        statusText_=tab==0?L"가구를 고른 뒤 방 안을 클릭해 원하는 곳에 놓으세요.":
            (tab==1?L"구매한 벽지를 클릭하면 방 전체에 바로 적용돼요.":L"구매한 바닥재를 클릭하면 바닥 전체에 바로 적용돼요.");
        return;
    }

    if(tab_==Tab::Furniture && InsideRect(x,y,PreviousPageBounds()))
    { furniturePage_=(furniturePage_+kFurniturePageCount-1)%kFurniturePageCount; selectedItem_=-1; return; }
    if(tab_==Tab::Furniture && InsideRect(x,y,NextPageBounds()))
    { furniturePage_=(furniturePage_+1)%kFurniturePageCount; selectedItem_=-1; return; }
    if(tab_==Tab::Furniture && movingPlacement_>=0 && InsideRect(x,y,PickUpBounds()))
    {
        RemovePlacement(movingPlacement_);
        movingPlacement_=-1;
        statusText_=L"가구를 수납했어요. 아래 가구 목록에서 다시 배치할 수 있어요.";
        return;
    }

    if(InsideRect(x,y,ToolbarBounds()))
    {
        for(int slot=0;slot<kFurniturePageSize;++slot)
        {
            if(!InsideRect(x,y,SlotBounds(slot))) continue;
            if(tab_==Tab::Furniture)
            {
                const int itemIndex=furniturePage_*kFurniturePageSize+slot;
                if(itemIndex>=kHouseFurnitureCount) return;
                if(ownedItems[itemIndex]-PlacedCount(itemIndex)<=0)
                {
                    statusText_=ownedItems[itemIndex]>0?L"구입한 가구가 모두 방에 놓여 있어요.":L"해온의 가구점에서 먼저 구매해 주세요.";
                    return;
                }
                selectedItem_=selectedItem_==itemIndex?-1:itemIndex;
                movingPlacement_=-1;
                statusText_=selectedItem_>=0?L"배치할 위치를 방 안에서 클릭하세요.":L"가구 선택을 취소했어요.";
                return;
            }
            if(tab_==Tab::Wallpaper)
            {
                if(slot==0) { wallpaperItem_=-1; statusText_=L"기본 해풍 벽지를 적용했어요."; return; }
                if(slot>4) return;
                const int itemIndex=17+slot;
                if(ownedItems[itemIndex]<=0) { statusText_=L"이 벽지는 해온의 가구점에서 구매할 수 있어요."; return; }
                wallpaperItem_=itemIndex;
                statusText_=L"새 벽지를 적용했어요. 다른 스타일을 골라 바꿀 수 있어요.";
                return;
            }
            if(tab_==Tab::Flooring)
            {
                if(slot==0) { flooringItem_=-1; statusText_=L"기본 오크 마루를 적용했어요."; return; }
                if(slot>4) return;
                const int itemIndex=21+slot;
                if(ownedItems[itemIndex]<=0) { statusText_=L"이 바닥재는 해온의 가구점에서 구매할 수 있어요."; return; }
                flooringItem_=itemIndex;
                statusText_=L"새 바닥재를 적용했어요. 다른 스타일을 골라 바꿀 수 있어요.";
                return;
            }
        }
        return;
    }

    if(tab_!=Tab::Furniture) return;
    const int hit=FindPlacementAt(x,y);
    if(movingPlacement_>=0)
    {
        if(hit>=0 && hit!=movingPlacement_)
        {
            movingPlacement_=hit;
            statusText_=L"가구를 선택했어요. 방 안의 새 위치를 클릭해 옮기세요.";
            return;
        }
        const int itemIndex=placements_[movingPlacement_].itemIndex;
        if(!CanPlaceAt(itemIndex,x,y) || PlacementOverlaps(itemIndex,x,y,movingPlacement_))
        { statusText_=L"다른 가구와 겹치지 않는 알맞은 위치를 클릭하세요."; return; }
        placements_[movingPlacement_].x=x;
        placements_[movingPlacement_].y=y;
        movingPlacement_=-1;
        statusText_=L"가구 위치를 옮겼어요.";
        return;
    }
    if(selectedItem_>=0)
    {
        if(hit>=0) { statusText_=L"다른 가구와 겹치지 않는 빈 곳을 선택하세요."; return; }
        if(!CanPlaceAt(selectedItem_,x,y) || PlacementOverlaps(selectedItem_,x,y))
        { statusText_=L"벽 장식은 벽에, 가구는 바닥의 빈 곳에 놓을 수 있어요."; return; }
        if(placementCount_>=kMaxPlacements)
        { statusText_=L"방에 더 놓을 자리가 없어요."; return; }
        placements_[placementCount_++]={selectedItem_,x,y};
        selectedItem_=-1;
        statusText_=L"가구를 원하는 위치에 배치했어요. 옮기려면 놓인 가구를 클릭하세요.";
        return;
    }
    if(hit>=0)
    {
        movingPlacement_=hit;
        statusText_=L"가구를 선택했어요. 방 안의 새 위치를 클릭해 옮기세요.";
    }
}

void HouseInteriorMode::Draw(HDC target,int clientWidth,int clientHeight,const int* ownedItems,int gold) const
{
    if(clientWidth<=0 || clientHeight<=0) return;
    HDC buffer=CreateCompatibleDC(target);
    HBITMAP bitmap=CreateCompatibleBitmap(target,clientWidth,clientHeight);
    HGDIOBJ oldBitmap=SelectObject(buffer,bitmap);
    Fill(buffer,0,0,clientWidth,clientHeight,C(17,27,29));
    const float scale=std::min(clientWidth/static_cast<float>(kCanvasWidth),clientHeight/static_cast<float>(kCanvasHeight));
    const int viewWidth=static_cast<int>(kCanvasWidth*scale),viewHeight=static_cast<int>(kCanvasHeight*scale);
    const int offsetX=(clientWidth-viewWidth)/2,offsetY=(clientHeight-viewHeight)/2;
    SetMapMode(buffer,MM_ANISOTROPIC);
    SetWindowExtEx(buffer,kCanvasWidth,kCanvasHeight,nullptr);
    SetViewportExtEx(buffer,viewWidth,viewHeight,nullptr);
    SetViewportOrgEx(buffer,offsetX,offsetY,nullptr);

    DrawRoom(buffer,placements_,placementCount_,movingPlacement_,wallpaperItem_,flooringItem_,elapsedSeconds_);
    DrawToolbar(buffer,tab_,furniturePage_,selectedItem_,movingPlacement_,wallpaperItem_,flooringItem_,
        placements_,placementCount_,ownedItems,statusText_);
    RECT goldBadge{1048,117,1228,155};
    RoundBox(buffer,goldBadge,C(43,57,50),C(191,165,111),8,1);
    wchar_t goldText[48]{}; wsprintfW(goldText,L"보유 골드  %d G",gold);
    Text(buffer,goldText,goldBadge,14,FW_BOLD,C(255,225,164),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
    SetMapMode(buffer,MM_TEXT); SetViewportOrgEx(buffer,0,0,nullptr);
    BitBlt(target,0,0,clientWidth,clientHeight,buffer,0,0,SRCCOPY);
    SelectObject(buffer,oldBitmap); DeleteObject(bitmap); DeleteDC(buffer);
}
