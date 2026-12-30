#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <gdt.h>
#include <idt.h>
#include <serial.h>

extern void idt_default_stub(void);

void write_c_serial(char c)
{
    (void)c;
}

static const uint64_t BASE_MASK =
    (UINT64_C(0xFFFF) << 16) | (UINT64_C(0xFF) << 32) |
    (UINT64_C(0xFF) << 56);
static const uint64_t LIMIT_MASK =
    UINT64_C(0xFFFF) | (UINT64_C(0xF) << 48);

static void test_base_fields(void)
{
    seg_descriptor_t descriptor = {.info = UINT64_MAX};
    uint64_t preserved = descriptor.info & ~BASE_MASK;

    seg_descriptor_set_base(&descriptor, UINT32_C(0x12345678));

    assert(seg_descriptor_get_base(&descriptor) == UINT32_C(0x12345678));
    assert((descriptor.info & ~BASE_MASK) == preserved);
    assert((descriptor.info & BASE_MASK) == UINT64_C(0x1200003456780000));
}

static void test_limit_fields(void)
{
    seg_descriptor_t descriptor = {.info = UINT64_MAX};
    uint64_t preserved = descriptor.info & ~LIMIT_MASK;

    seg_descriptor_set_limit(&descriptor, UINT32_C(0xABCDE));

    assert(seg_descriptor_get_limit(&descriptor) == UINT32_C(0xABCDE));
    assert((descriptor.info & ~LIMIT_MASK) == preserved);
    assert((descriptor.info & LIMIT_MASK) == UINT64_C(0x000A00000000BCDE));
}

static void test_limit_rejects_overflow(void)
{
    seg_descriptor_t descriptor = {.info = UINT64_C(0x123456789ABCDEF0)};
    uint64_t original = descriptor.info;

    seg_descriptor_set_limit(&descriptor, UINT32_C(0x100000));

    assert(descriptor.info == original);
}

static void test_base_and_limit_preserve_each_other(void)
{
    seg_descriptor_t descriptor = {0};

    seg_descriptor_set_base(&descriptor, UINT32_C(0x89ABCDEF));
    seg_descriptor_set_limit(&descriptor, UINT32_C(0x54321));

    assert(seg_descriptor_get_base(&descriptor) == UINT32_C(0x89ABCDEF));
    assert(seg_descriptor_get_limit(&descriptor) == UINT32_C(0x54321));
}

static void test_fallback_idt(void)
{
    _Static_assert(sizeof(idt_entry_t) == 16, "IDT entries must be 16 bytes");
    _Static_assert(sizeof(idt_descriptor_t) == 10, "IDTR operand must be 10 bytes");
    init_idt();
    assert(idt_descriptor.base == idt);
    assert(idt_descriptor.limit == sizeof(idt) - 1);
    for (int i = 0; i < IDT_SIZE; i++)
    {
        uintptr_t address = (uintptr_t)idt[i].offset_low |
                            ((uintptr_t)idt[i].offset_mid << 16) |
                            ((uintptr_t)idt[i].offset_high << 32);
        assert(address == (uintptr_t)idt_default_stub);
        assert(idt[i].seg_selector == 0x08);
        assert(idt[i].type_attr == 0x8e);
        assert(idt[i].ist == 0);
        assert(idt[i].zero == 0);
    }
}

int main(void)
{
    test_base_fields();
    test_limit_fields();
    test_limit_rejects_overflow();
    test_base_and_limit_preserve_each_other();
    test_fallback_idt();
    return 0;
}
