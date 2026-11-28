// Copyright 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "android-qemu2-glue/emulation/virtio-input-rotary.h"

#include "qemu/osdep.h"

#include "hw/virtio/virtio.h"
#include "hw/virtio/virtio-input.h"
#include "hw/virtio/virtio-pci.h"
#include "standard-headers/linux/input.h"

#define TYPE_VIRTIO_INPUT_ROTARY "virtio_input_rotary"
#define TYPE_VIRTIO_INPUT_ROTARY_PCI "virtio_input_rotary_pci"

static VirtIOInput* s_virtio_rotary_device;

typedef struct VirtIOInputRotary {
    VirtIOInput parent_obj;
} VirtIOInputRotary;

typedef struct VirtIOInputRotaryPCI {
      VirtIOPCIProxy parent_obj;
      VirtIOInputRotary vdev;
} VirtIOInputRotaryPCI;

#define VIRTIO_INPUT_ROTARY_PCI(obj) \
    OBJECT_CHECK(VirtIOInputRotaryPCI, (obj), TYPE_VIRTIO_INPUT_ROTARY_PCI)

static struct virtio_input_config virtio_input_rotary_config[] = {
    {
        .select = VIRTIO_INPUT_CFG_ID_NAME,
        .size = sizeof(TYPE_VIRTIO_INPUT_ROTARY),
        .u.string = TYPE_VIRTIO_INPUT_ROTARY
    },
    {
        .select = VIRTIO_INPUT_CFG_ID_DEVIDS,
        .size = sizeof(struct virtio_input_devids),
        .u.ids = {
            .bustype = const_le16(BUS_VIRTUAL),
            .vendor = const_le16(0),
            .product = const_le16(0),
            .version = const_le16(0),
        }
    },
    {},
};

static void virtio_input_rotary_add_wheel(VirtIOInput* vinput) {
    virtio_input_config cfg = {};

    memset(&cfg, 0, sizeof(virtio_input_config));

    uint8_t input_code = REL_WHEEL;

    int byte = input_code / 8;
    int bit = input_code % 8;

    cfg.select = VIRTIO_INPUT_CFG_EV_BITS;
    cfg.subsel = EV_REL;
    cfg.size = byte + 1;
    cfg.u.bitmap[byte] = 1 << bit;

    virtio_input_add_config(vinput, &cfg);
}

static void virtio_input_rotary_init(Object* obj) {
    VirtIOInput* vinput = VIRTIO_INPUT(obj);

    s_virtio_rotary_device = vinput;

    virtio_input_init_config(vinput, virtio_input_rotary_config);
    virtio_input_rotary_add_wheel(vinput);
}

static void virtio_input_rotary_pci_init(Object* obj) {
    VirtIOInputRotaryPCI* dev = VIRTIO_INPUT_ROTARY_PCI(obj);
    virtio_instance_init_common(obj,
                                &dev->vdev,
                                sizeof(dev->vdev),
                                TYPE_VIRTIO_INPUT_ROTARY);
}

/* RP Duo gamepad: a separate virtio device keeps touch input independent. */
#define TYPE_RP_GAMEPAD "rp-duo-gamepad"
#define TYPE_RP_GAMEPAD_PCI "rp-duo-gamepad-pci"

typedef struct RpGamepad {
    VirtIOInput parent_obj;
} RpGamepad;

typedef struct RpGamepadPCI {
    VirtIOPCIProxy parent_obj;
    RpGamepad vdev;
} RpGamepadPCI;

static VirtIOInput* s_rp_gamepad;

static struct virtio_input_config rp_gamepad_config[] = {
    { .select = VIRTIO_INPUT_CFG_ID_NAME,
      .size = sizeof("RP Duo Lite Gamepad"),
      .u.string = "RP Duo Lite Gamepad" },
    { .select = VIRTIO_INPUT_CFG_ID_DEVIDS,
      .size = sizeof(struct virtio_input_devids),
      .u.ids = { .bustype = const_le16(BUS_VIRTUAL),
                 .vendor = const_le16(0x18d1),
                 .product = const_le16(0xd001),
                 .version = const_le16(1) } },
    {},
};

static void rp_gamepad_add_bits(VirtIOInput* input, int type,
                                const unsigned short* codes, size_t count) {
    virtio_input_config cfg = {};
    cfg.select = VIRTIO_INPUT_CFG_EV_BITS;
    cfg.subsel = type;
    for (size_t i = 0; i < count; ++i) {
        int byte = codes[i] / 8;
        cfg.u.bitmap[byte] |= 1u << (codes[i] % 8);
        if (cfg.size < byte + 1) cfg.size = byte + 1;
    }
    virtio_input_add_config(input, &cfg);
}

static void rp_gamepad_init(Object* obj) {
    VirtIOInput* input = VIRTIO_INPUT(obj);
    s_rp_gamepad = input;
    virtio_input_init_config(input, rp_gamepad_config);
    static const unsigned short keys[] = {
        BTN_A, BTN_B, BTN_X, BTN_Y, BTN_TL, BTN_TR,
        BTN_TL2, BTN_TR2, BTN_SELECT, BTN_START, BTN_MODE,
        BTN_THUMBL, BTN_THUMBR,
        BTN_DPAD_UP, BTN_DPAD_DOWN, BTN_DPAD_LEFT, BTN_DPAD_RIGHT,
    };
    static const unsigned short axes[] = { ABS_X, ABS_Y, ABS_RX, ABS_RY,
                                           ABS_Z, ABS_RZ, ABS_HAT0X, ABS_HAT0Y };
    rp_gamepad_add_bits(input, EV_KEY, keys, ARRAY_SIZE(keys));
    rp_gamepad_add_bits(input, EV_ABS, axes, ARRAY_SIZE(axes));
    for (size_t i = 0; i < ARRAY_SIZE(axes); ++i) {
        virtio_input_config cfg = {};
        cfg.select = VIRTIO_INPUT_CFG_ABS_INFO;
        cfg.subsel = axes[i];
        cfg.size = sizeof(virtio_input_absinfo);
        int min = (axes[i] == ABS_Z || axes[i] == ABS_RZ) ? 0 :
                  (axes[i] == ABS_HAT0X || axes[i] == ABS_HAT0Y) ? -1 : -32767;
        int max = (axes[i] == ABS_Z || axes[i] == ABS_RZ) ? 255 :
                  (axes[i] == ABS_HAT0X || axes[i] == ABS_HAT0Y) ? 1 : 32767;
        cfg.u.abs.min = cpu_to_le32(min);
        cfg.u.abs.max = cpu_to_le32(max);
        virtio_input_add_config(input, &cfg);
    }
}

static void rp_gamepad_pci_init(Object* obj) {
    RpGamepadPCI* dev = OBJECT_CHECK(RpGamepadPCI, obj, TYPE_RP_GAMEPAD_PCI);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev), TYPE_RP_GAMEPAD);
}

void rp_gamepad_send_event(int type, int code, int value) {
    if (!s_rp_gamepad) return;
    virtio_input_event event = {
        .type = cpu_to_le16(type),
        .code = cpu_to_le16(code),
        .value = cpu_to_le32(value),
    };
    virtio_input_send(s_rp_gamepad, &event);
}

static const TypeInfo types[] = {
    { .name = TYPE_RP_GAMEPAD, .parent = TYPE_VIRTIO_INPUT,
      .instance_size = sizeof(RpGamepad), .instance_init = rp_gamepad_init },
    { .name = TYPE_RP_GAMEPAD_PCI, .parent = TYPE_VIRTIO_INPUT_PCI,
      .instance_size = sizeof(RpGamepadPCI), .instance_init = rp_gamepad_pci_init },
    {
        .name = TYPE_VIRTIO_INPUT_ROTARY_PCI,
        .parent = TYPE_VIRTIO_INPUT_PCI,
        .instance_size = sizeof(VirtIOInputRotaryPCI),
        .instance_init = virtio_input_rotary_pci_init
    },
    {
        .name = TYPE_VIRTIO_INPUT_ROTARY,
        .parent = TYPE_VIRTIO_INPUT,
        .instance_size = sizeof(VirtIOInputRotary),
        .instance_init = virtio_input_rotary_init,
    },
};

DEFINE_TYPES(types)

void virtio_send_rotary_event(int delta) {
    VirtIOInput* vinput = VIRTIO_INPUT(s_virtio_rotary_device);

    if (vinput) {
        virtio_input_event motion_event = {
            .type = cpu_to_le16(EV_REL),
            .code = cpu_to_le16(REL_WHEEL),
            .value = cpu_to_le32(delta),
        };
        virtio_input_send(vinput, &motion_event);

        virtio_input_event flush_event = {
            .type = cpu_to_le16(EV_SYN),
            .code = cpu_to_le16(SYN_REPORT),
            .value = 0
        };
        virtio_input_send(vinput, &flush_event);
    }
}
