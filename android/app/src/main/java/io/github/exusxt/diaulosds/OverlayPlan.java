package io.github.exusxt.diaulosds;

// Screen-space geometry only: the SDL surface is not part of this layout.
final class OverlayPlan {
    final int[] panel, toggle, workshop;
    OverlayPlan(int w,int h,int left,int right,int top,int bottom,int gap,int buttonWidth,int buttonHeight) {
        int x0=Math.min(w,left+gap), x1=Math.max(x0,w-right-gap);
        int y0=Math.min(h,top+gap), y1=Math.max(y0,h-bottom-gap);
        int bw=Math.min(buttonWidth,Math.max(0,(x1-x0-gap)/2));
        int bh=Math.min(buttonHeight,y1-y0);
        toggle=new int[]{x1-bw,y0,x1,y0+bh};
        workshop=new int[]{Math.max(x0,x1-2*bw-gap),y0,Math.max(x0,x1-bw-gap),y0+bh};
        int py=Math.min(y1,y0+bh+gap);
        int pw=Math.min(x1-x0,(y1-py)*4/3);
        int ph=y1-py, px=x0+(x1-x0-pw)/2;
        panel=new int[]{px,py,px+pw,py+ph};
    }
}
