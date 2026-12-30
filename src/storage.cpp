#include "felix/storage.h"

#include <cassert>

/**
 * @file
 * @brief The implementation of the memory and of the registers.
 * @details
 * The bytes are combined one by one, so the result does not depend on the
 * order of the bytes of the host.
 */

namespace felix
{

  namespace
  {

    /**
     * @brief Combines some bytes into a number.
     * @details
     * The first byte is the most significant one.
     * @param [in] p The first byte.
     * @param [in] size The number of bytes, at most 8.
     * @return The number.
     */
    std::uint64_t
    get (const std::uint8_t* p, unsigned size)
    {
      std::uint64_t value = 0;
      for (unsigned i = 0; i < size; ++i)
        value = value << 8 | p[i];
      return value;
    }

    /**
     * @brief Splits a number into bytes.
     * @details
     * The first byte is the most significant one. The part of the number that
     * does not fit is ignored.
     * @param [out] p The first byte.
     * @param [in] size The number of bytes, at most 8.
     * @param [in] value The number.
     * @par Returns
     *  Nothing.
     */
    void
    put (std::uint8_t* p, unsigned size, std::uint64_t value)
    {
      for (unsigned i = size; i-- > 0; value >>= 8)
        p[i] = static_cast<std::uint8_t> (value);
    }

    /**
     * @brief Calculates the address that the machine uses for an operand.
     * @details
     * The address is cut to 18 bits, and then decreased to a multiple of the
     * size (p. 101). Another size is a mistake of the simulator, detected by
     * an assertion.
     * @param [in] address The address.
     * @param [in] size The number of bytes: 1, 2, 4, or 8.
     * @return The address of the first byte.
     */
    std::uint32_t
    align (std::uint32_t address, unsigned size)
    {
      assert (size == 1 || size == 2 || size == 4 || size == 8);
      return address & address_mask & ~(size - 1);
    }

    /**
     * @brief Cuts a number to a size.
     * @details
     * The size 8 is separate, because a shift with 64 positions is not
     * defined in C++.
     * @param [in] value The number.
     * @param [in] size The number of bytes: 1, 2, 4, or 8.
     * @return The last bytes of the number.
     */
    std::uint64_t
    keep (std::uint64_t value, unsigned size)
    {
      return size == 8 ? value
                       : value & ((std::uint64_t{ 1 } << (8 * size)) - 1);
    }

  } // namespace

  /**
   * @details
   * The address is cut to 18 bits, and then decreased to a multiple of the
   * size, as the machine does (p. 101); an operand never passes from the
   * registers to the memory.
   */
  std::uint64_t
  Storage::read (std::uint32_t address, unsigned size) const
  {
    const std::uint32_t a = align (address, size);
    return get (a < register_bytes ? &registers_[a] : &memory_[a], size);
  }

  /**
   * @details
   * The address is changed as in `read()`. The change is recorded with the
   * address and the value that were used, even if the content is the same.
   */
  void
  Storage::write (std::uint32_t address, unsigned size, std::uint64_t value)
  {
    const std::uint32_t a = align (address, size);
    put (a < register_bytes ? &registers_[a] : &memory_[a], size, value);
    if (log_)
      log_->push_back ({ a, size, keep (value, size) });
  }

  /**
   * @details
   * The address is cut to 18 bits, and decreased to a multiple of 4.
   */
  std::uint32_t
  Storage::fetch (std::uint32_t address) const
  {
    return static_cast<std::uint32_t> (get (&memory_[align (address, 4)], 4));
  }

  /**
   * @details
   * It is the same as an operand of 4 bytes at the address 4r.
   */
  std::uint32_t
  Storage::reg (unsigned r) const
  {
    return static_cast<std::uint32_t> (get (&registers_[4 * (r & 15)], 4));
  }

  /**
   * @details
   * It uses `write()`, so the change is recorded.
   */
  void
  Storage::set_reg (unsigned r, std::uint32_t value)
  {
    write (4 * (r & 15), 4, value);
  }

} // namespace felix
