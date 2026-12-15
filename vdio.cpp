

#include "vdio.h"
#include <iostream>

namespace lfr
{
	int d[9][2] = { {-1,-1},{0,-1}, {1,-1},
		{-1,0},{0,0},{1,0},
		{-1,1},{0,1},{1,1} };
	const char* postfix = ".txt";
}

game_life::game_life(const char* name)
{
	//std::cerr << " ERRor";
	FILE* f_f = fopen(name, "rb");
	if (!f_f)
	{
		std::cerr << "ERROR OPEN FILE\n";
		return;
	}

	unsigned char header[54];
	if (std::fread(header, 1, 54, f_f) != 54)
	{
		std::fclose(f_f);
		std::cerr << " ERROR READ\n";
		return;
	}

	if (header[0] != 'B' || header[1] != 'M') {
		std::fclose(f_f);
		std::cerr << " ERROR FILE TYPE\n";
		return ;
	}

	uint32_t data_offset = *reinterpret_cast<uint32_t*>(&header[10]);
	width = *reinterpret_cast<int32_t*>(&header[18]);
	height = *reinterpret_cast<int32_t*>(&header[22]);
	uint16_t bpp = *reinterpret_cast<uint16_t*>(&header[28]);
	uint32_t compression = *reinterpret_cast<uint32_t*>(&header[30]);
	
	if (bpp != 24 || compression != 0 || width <= 0 || height == 0) {
		std::fclose(f_f);
		std::cerr << " ERROR TYPE\n";
		return ;
	}

	bool top_down = (height < 0);
	if (top_down) height = -height;


	// В BMP длина каждой строки в файле выравнивается до кратности 4 байтам
	int row_padded = (width * 3 + 3) & (~3);
	unsigned char* row_buf = static_cast<unsigned char*>(std::malloc(row_padded));
	rgbx = static_cast<unsigned char*>(std::malloc(width * height * 4));

	if (!row_buf || !rgbx) {
		std::free(row_buf);
		std::free(rgbx);
		std::fclose(f_f);
		std::cerr << " ERROR MEMORY\n";
		return ;
	}

	// Переходим к началу пиксельных данных
	std::fseek(f_f, data_offset, SEEK_SET);

	for (int y = 0; y < height; ++y) {
		if (std::fread(row_buf, 1, row_padded, f_f) != static_cast<size_t>(row_padded)) {
			std::free(row_buf);
			std::free(rgbx);
			std::fclose(f_f);
			std::cerr << " ERROR READING\n";
			return ;
		}

		// Обычно в BMP строки хранятся снизу вверх (y = 0 — нижняя строка)
		int dst_y = top_down ? y : (height - 1 - y);

		for (int x = 0; x < width; ++x) {
			int src_idx = x * 3;
			int dst_idx = (dst_y * width + x) * 4;

			rgbx[dst_idx + 0] = row_buf[src_idx + 2]; // R (в BMP лежит третьим)
			rgbx[dst_idx + 1] = row_buf[src_idx + 1]; // G
			rgbx[dst_idx + 2] = row_buf[src_idx + 0]; // B (в BMP лежит первым)
			rgbx[dst_idx + 3] = 255;                  // X (заглушка)
		}
	}

	std::free(row_buf);

	std::fclose(f_f);
	
}

bool game_life::is_out(pxl p)
{
	if (p.x < 0 || p.x >= width || p.y < 0 || p.y >= height) return 1;
	return 0;
}
int game_life::idx_(pxl p)
{
	return (p.y * width + p.x) * 4;
}
void game_life::set_pixel(pxl p, bool alive)
{
	if (is_out(p)) return;
	int idx = idx_(p);
	unsigned char value = alive ? 0 : 255;
	rgbx[idx + 0] = value;
	rgbx[idx + 1] = value;
	rgbx[idx + 2] = value;
	rgbx[idx + 3] = 255;
}
bool game_life::is_pixel_alive(pxl p)
{
	if (is_out(p)) return 0;
	int idx = idx_(p);
	return (rgbx[idx + 0] == 0 && rgbx[idx + 1] == 0 && rgbx[idx + 2] == 0);
}

bool save_bmp_rgbx(const char* filename, const unsigned char* rgbx, int width, int height) {
	if (!rgbx || width <= 0 || height <= 0) return false;

	FILE* fp = std::fopen(filename, "wb");
	if (!fp) return false;

	// В 24-битном BMP каждая строка выравнивается до кратности 4 байтам
	int row_padded = (width * 3 + 3) & (~3);
	uint32_t pixel_data_size = static_cast<uint32_t>(row_padded * height);
	uint32_t file_size = 54 + pixel_data_size;

	// Формируем 54-байтный заголовок (обнуляем всё через memset)
	unsigned char header[54];
	std::memset(header, 0, sizeof(header));

	// 1. BITMAPFILEHEADER (14 байт)
	header[0] = 'B';
	header[1] = 'M';
	*reinterpret_cast<uint32_t*>(&header[2]) = file_size; // Общий размер файла
	*reinterpret_cast<uint32_t*>(&header[10]) = 54;        // Смещение до пикселей

	// 2. BITMAPINFOHEADER (40 байт)
	*reinterpret_cast<uint32_t*>(&header[14]) = 40;              // Размер этого заголовка
	*reinterpret_cast<int32_t*>(&header[18]) = width;           // Ширина
	*reinterpret_cast<int32_t*>(&header[22]) = height;          // Высота (> 0 значит снизу вверх)
	*reinterpret_cast<uint16_t*>(&header[26]) = 1;               // Плоскости (всегда 1)
	*reinterpret_cast<uint16_t*>(&header[28]) = 24;              // 24 бита на пиксель (BGR)
	*reinterpret_cast<uint32_t*>(&header[34]) = pixel_data_size; // Размер данных пикселей

	// Записываем заголовок в файл
	if (std::fwrite(header, 1, 54, fp) != 54) {
		std::cerr << "ERROR WRITE\n";
		std::fclose(fp);
		return false;
	}

	// Временный буфер для одной строки файла (сразу обнуляем, чтобы байты выравнивания были 0)
	unsigned char* row_buf = static_cast<unsigned char*>(std::calloc(row_padded, 1));
	if (!row_buf) {
		std::cerr << "ERROR SAVE MEMORY\n";
		std::fclose(fp);
		return false;
	}

	// Записываем строки снизу вверх (от height - 1 до 0)
	for (int y = height - 1; y >= 0; --y) {
		for (int x = 0; x < width; ++x) {
			int src_idx = (y * width + x) * 4;
			int dst_idx = x * 3;

			row_buf[dst_idx + 0] = rgbx[src_idx + 2]; // B
			row_buf[dst_idx + 1] = rgbx[src_idx + 1]; // G
			row_buf[dst_idx + 2] = rgbx[src_idx + 0]; // R
			// Байты выравнивания в конце row_buf (если есть) уже равны 0 благодаря calloc
		}

		if (std::fwrite(row_buf, 1, row_padded, fp) != static_cast<size_t>(row_padded)) {
			std::free(row_buf);
			std::fclose(fp);
			return false;
		}
	}

	std::free(row_buf);
	std::fclose(fp);
	return true;
}


void game_life::generation(size_t n)
{
	int life_ = 0;
	bool l = 0;
	FILE* f_f = fopen("vd.mpg", "wb");
	for (size_t count = 0; count < n; ++count)
	{
		for (size_t i = 0; i < height; ++i)
		{
			for (size_t j = 0; j < width; ++j)
			{
				l = 0;
				for (size_t k = 0; k < 9; ++k)
				{
					if (is_pixel_alive({ (int)j + lfr::d[k][0], (int)i + lfr::d[k][1] }))
					{
						if (k == 4) l = 1;
						++life_;
					}
				}

				if (l)
				{
					if (life_ > 3 || life_ < 2)
						set_pixel({ (int)j,(int)i }, 0);
				}
				else
				{
					if (life_ == 3)
						set_pixel({ (int)j,(int)i }, 1);
				}
				life_ = 0;
			}
		}

		//std::cout << " k";
		jo_write_mpeg(f_f, rgbx, width, height, 20);
	}
	fclose(f_f);
}

