#ifndef XORCODEC_H
#define XORCODEC_H

#include <array>
#include <cstddef>
#include <cstdint>

/*!
 * \file xorcodec.h
 * \brief Потоковое XOR-преобразование с 8-байтным ключом.
 *
 * Модуль намеренно не зависит от Qt, чтобы его можно было собрать и
 * протестировать обычным компилятором (см. tests/Makefile).
 *
 * ВАЖНО: это обратимая обфускация, а не шифрование. Ключ повторяется каждые
 * 8 байт, поэтому поток уязвим для частотного анализа и атаки по известному
 * открытому тексту. Для защиты данных нужна настоящая криптография
 * (AES-GCM, ChaCha20-Poly1305) из проверенной библиотеки.
 */

namespace xorcodec {

constexpr std::size_t kKeySize = 8;
using Key = std::array<unsigned char, kKeySize>;

/*! Разбирает 16 шестнадцатеричных символов в 8-байтный ключ.
 *  Возвращает false, если длина не 16 или встретился не-Hex символ.
 *  \a out не изменяется при ошибке. */
bool parseHexKey(const char* hex, std::size_t length, Key& out);

/*! Применяет XOR к буферу.
 *  \a streamOffset — смещение буфера в общем потоке: ключ продолжается с той
 *  позиции, где закончился предыдущий вызов, поэтому разбиение файла на
 *  блоки произвольного размера не меняет результат.
 *  Функция обратима: applyXor(applyXor(x)) == x. */
void applyXor(unsigned char* data,
              std::size_t size,
              const Key& key,
              std::uint64_t streamOffset);

} // namespace xorcodec

#endif // XORCODEC_H
