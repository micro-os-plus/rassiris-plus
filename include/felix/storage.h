#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

/**
 * @file
 * @brief The main memory and the general registers.
 * @details
 * It decides only if an operand address names a register or the memory. The
 * calculation of the addresses, and the traps, are in the processor
 * (`cpu.h`).
 */

namespace felix
{

  /**
   * @brief The size of the main memory, in bytes.
   * @details
   * It is the largest memory that can be addressed with 18 bits.
   */
  inline constexpr std::uint32_t memory_size = 256 * 1024;

  /**
   * @brief The mask that cuts an address to 18 bits.
   * @details
   * An address after the end of the memory continues from 0.
   */
  inline constexpr std::uint32_t address_mask = memory_size - 1;

  /**
   * @brief The number of bytes of the general registers, R0 to R15.
   * @details
   * It is also the first operand address that names the memory.
   */
  inline constexpr std::uint32_t register_bytes = 64;

  /**
   * @brief A change of the memory or of a register.
   * @details
   * The changes are recorded by `Storage`, and shown by the trace.
   */
  struct Write
  {
    /**
     * @brief The address of the first byte that was changed.
     * @details
     * It is a multiple of the size. Below 64 it is a byte of a register.
     */
    std::uint32_t address;

    /**
     * @brief The number of bytes.
     * @details
     * It is 1, 2, 4, or 8.
     */
    unsigned size;

    /**
     * @brief The new value.
     * @details
     * It is at the right, and the bits that do not fit in the size are 0.
     */
    std::uint64_t value;

    /**
     * @brief Compares two changes.
     * @details
     * They are equal when all the members are equal. The parameter is the
     * change to compare with.
     * @retval true The changes are equal.
     * @retval false The changes are different.
     */
    bool
    operator== (const Write&) const
        = default;
  };

  /**
   * @brief The main memory and the general registers.
   * @details
   * The memory is big-endian. An *operand* address below 64 names a byte of
   * the general registers, where the register n starts at 4n; an
   * *instruction* address always names the memory. The bytes 0 to 63 of the
   * memory exist, but only the instruction fetches see them.
   */
  class Storage
  {
  public:
    /**
     * @brief Constructs the storage.
     * @details
     * All the bytes of the memory and of the registers are 0.
     * @par Parameters
     *  None.
     */
    Storage () : memory_ (memory_size)
    {
    }

    /**
     * @brief Reads an operand.
     * @param [in] address The address, of a register byte or of the memory.
     * @param [in] size The number of bytes: 1, 2, 4, or 8.
     * @return The value, at the right, extended with zeros.
     */
    std::uint64_t
    read (std::uint32_t address, unsigned size) const;

    /**
     * @brief Writes an operand.
     * @param [in] address The address, of a register byte or of the memory.
     * @param [in] size The number of bytes: 1, 2, 4, or 8.
     * @param [in] value The value; the bits that do not fit are ignored.
     * @par Returns
     *  Nothing.
     */
    void
    write (std::uint32_t address, unsigned size, std::uint64_t value);

    /**
     * @brief Reads a word of the memory, as an instruction.
     * @param [in] address The address; below 64 it is also in the memory.
     * @return The word.
     */
    std::uint32_t
    fetch (std::uint32_t address) const;

    /**
     * @brief Gets the content of a register.
     * @param [in] r The number of the register; only its last 4 bits count.
     * @return The word in the register.
     */
    std::uint32_t
    reg (unsigned r) const;

    /**
     * @brief Changes the content of a register.
     * @param [in] r The number of the register; only its last 4 bits count.
     * @param [in] value The new content.
     * @par Returns
     *  Nothing.
     */
    void
    set_reg (unsigned r, std::uint32_t value);

    /**
     * @brief Gets the bytes of the memory, to change them.
     * @details
     * It is intended for the loaders. The first 64 bytes are those of the
     * memory, not the registers, and the changes are not recorded.
     * @par Parameters
     *  None.
     * @return The whole memory.
     */
    std::span<std::uint8_t>
    memory ()
    {
      return memory_;
    }

    /**
     * @brief Gets the bytes of the memory, to read them.
     * @details
     * The first 64 bytes are those of the memory, not the registers.
     * @par Parameters
     *  None.
     * @return The whole memory.
     */
    std::span<const std::uint8_t>
    memory () const
    {
      return memory_;
    }

    /**
     * @brief Starts or stops the recording of the changes.
     * @details
     * Each call of `write()` and of `set_reg()` appends its change to the
     * list. The processor uses it for the trace.
     * @param [in] log The list, which must exist until the recording is
     *  stopped, or null to stop.
     * @par Returns
     *  Nothing.
     */
    void
    log_writes_to (std::vector<Write>* log)
    {
      log_ = log;
    }

  private:
    /**
     * @brief The bytes of the memory.
     * @details
     * The size is always `memory_size`.
     */
    std::vector<std::uint8_t> memory_;

    /**
     * @brief The bytes of the registers.
     * @details
     * They are in the order of the operand addresses, from R0 to R15.
     */
    std::array<std::uint8_t, register_bytes> registers_{};

    /**
     * @brief The list where the changes are recorded.
     * @details
     * It is null when they are not recorded; the list belongs to the caller
     * of `log_writes_to()`.
     */
    std::vector<Write>* log_ = nullptr;
  };

} // namespace felix
