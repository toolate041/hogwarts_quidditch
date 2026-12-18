#ifndef _TEXTURE_MANAGER_H_
#define _TEXTURE_MANAGER_H_

// =====================================================================
// TextureManager：纹理管理（参考实验4.1 load_texture_STBImage）
// 使用 stb_image 读取 PNG/JPG 图片，生成 OpenGL 纹理对象
// 与实验4.1 相比增加了：GL_REPEAT 重复寻址 + Mipmap 多级渐远纹理（减少远处草地摩尔纹）
// =====================================================================

#include "Angel.h"
#include <string>
#include <map>

class TextureManager
{
public:
	// 读取纹理图片；若同名纹理已加载则直接返回已有的纹理 ID
	GLuint load(const std::string& fileName);
	// 释放指定纹理（用于按需切换 4K 主角贴图，降低核显共享显存占用）
	void unload(const std::string& fileName);
	// 释放所有纹理
	void cleanAll();

private:
	std::map<std::string, GLuint> textures;
};

#endif
