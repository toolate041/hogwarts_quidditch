#include "TextureManager.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

GLuint TextureManager::load(const std::string& fileName)
{
	std::map<std::string, GLuint>::iterator it = textures.find(fileName);
	if (it != textures.end()) return it->second;

	GLuint texture;
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);

	int width = 0, height = 0, channels = 0;
	// 读取图片时先上下翻转，否则显示出来是倒过来的图片（与实验4.1 一致）
	stbi_set_flip_vertically_on_load(true);
	unsigned char* pixels = stbi_load(fileName.c_str(), &width, &height, &channels, 0);

	if (pixels == NULL) {
		// 读取失败时生成一张 2x2 的品红色纹理，便于发现缺失的图片
		std::cerr << "[纹理] 读取失败: " << fileName << std::endl;
		unsigned char fallback[12] = { 255, 0, 255, 255, 0, 255, 255, 0, 255, 255, 0, 255 };
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE, fallback);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	}
	else {
		GLenum format = GL_RGB;
		GLint  internalFmt = GL_RGB8;
		if (channels == 1) {
			format = GL_RED;
			internalFmt = GL_R8;
		}
		else if (channels == 4) {
			format = GL_RGBA;
			internalFmt = GL_RGBA8;
		}
		// 调整行对齐格式（宽度×通道数不是 4 的倍数时需要）
		if (width * channels % 4 != 0) glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, internalFmt, width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		stbi_image_free(pixels);
		std::cout << "[纹理] 已加载: " << fileName << " (" << width << "x" << height << ")" << std::endl;
	}

	// 生成多级渐远纹理，远处的草地/石墙更平滑
	glGenerateMipmap(GL_TEXTURE_2D);
	// 纹理坐标超出 [0,1] 时重复平铺（用于大面积草地与石砖墙）
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	// 线性插值 + 三线性 Mipmap + 4x 各向异性（在核显上大幅提升纹理缓存命中率，画面仍保持清晰）
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, 0.0f);
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT     0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif
	while (glGetError() != GL_NO_ERROR) {}
	GLfloat maxAniso = 1.0f;
	glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
	if (glGetError() == GL_NO_ERROR && maxAniso > 1.0f) {
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, (maxAniso > 4.0f) ? 4.0f : maxAniso);
	}

	textures[fileName] = texture;
	return texture;
}

void TextureManager::unload(const std::string& fileName)
{
	std::map<std::string, GLuint>::iterator it = textures.find(fileName);
	if (it != textures.end()) {
		if (it->second) glDeleteTextures(1, &it->second);
		textures.erase(it);
	}
}

void TextureManager::cleanAll()
{
	for (std::map<std::string, GLuint>::iterator it = textures.begin(); it != textures.end(); ++it)
		glDeleteTextures(1, &it->second);
	textures.clear();
}
