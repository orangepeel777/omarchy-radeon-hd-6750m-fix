#define _GNU_SOURCE
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <gbm.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <poll.h>
#define CHECK(x) do { if(!(x)){ fprintf(stderr,"failed line %d: %s (EGL 0x%x)\n",__LINE__,#x,eglGetError()); return 1;} } while(0)
static int countfds(void) {
 DIR *d=opendir("/proc/self/fd"); int n=0;
 if(!d)return -1;
 while(readdir(d))n++;
 closedir(d);return n;
}
int main(void){
 int fd=open(getenv("RENDER_NODE") ?: "/dev/dri/renderD128",O_RDWR|O_CLOEXEC);
 CHECK(fd>=0);
 struct gbm_device *dev=gbm_create_device(fd);CHECK(dev);
 EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR,dev,NULL);
 CHECK(eglInitialize(d,NULL,NULL));
 EGLint a[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
 EGLContext ctx=eglCreateContext(d,EGL_NO_CONFIG_KHR,EGL_NO_CONTEXT,a);CHECK(ctx);
 CHECK(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,ctx));
 printf("GPU: %s, OpenGL: %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));
 if(!strstr(eglQueryString(d,EGL_EXTENSIONS),"EGL_ANDROID_native_fence_sync")){
  puts("Native fence support: absent");return 2;
 }
 PFNEGLDUPNATIVEFENCEFDANDROIDPROC dupfd=(PFNEGLDUPNATIVEFENCEFDANDROIDPROC)eglGetProcAddress("eglDupNativeFenceFDANDROID");
 CHECK(dupfd);
 GLuint f,rb; glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);
 glGenRenderbuffers(1,&rb);glBindRenderbuffer(GL_RENDERBUFFER,rb);
 glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA4,256,256);
 glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
 CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 int base=0;
 for(int i=0;i<1024;i++){
  unsigned char px[4];
  glClearColor(i&1,0,1,1);glClear(GL_COLOR_BUFFER_BIT);
  EGLSync s=eglCreateSync(d,EGL_SYNC_NATIVE_FENCE_ANDROID,NULL);CHECK(s);
  glFlush();
  int out=dupfd(d,s); CHECK(out>=0);
  CHECK(eglDestroySync(d,s));
  struct pollfd p={.fd=out,.events=POLLIN};
  CHECK(poll(&p,1,2000)==1 && (p.revents&POLLIN));
  const EGLAttrib args[]={EGL_SYNC_NATIVE_FENCE_FD_ANDROID,out,EGL_NONE};
  EGLSync in=eglCreateSync(d,EGL_SYNC_NATIVE_FENCE_ANDROID,args);CHECK(in);
  CHECK(eglWaitSync(d,in,0));CHECK(eglClientWaitSync(d,in,0,2000000000)==EGL_CONDITION_SATISFIED);
  CHECK(eglDestroySync(d,in));
  glReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
  CHECK(glGetError()==GL_NO_ERROR && px[0]==255*(i&1) && px[2]==255);
  if(i==31)base=countfds();
 }
 printf("Passed 1024 native fence round trips and pixel checks. Open files: %d -> %d\n",base,countfds());
 glDeleteRenderbuffers(1,&rb);glDeleteFramebuffers(1,&f);
 eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
 eglDestroyContext(d,ctx);eglTerminate(d);gbm_device_destroy(dev);close(fd);return 0;
}
