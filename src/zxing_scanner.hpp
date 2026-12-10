#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/rect2i.hpp>

namespace godot {
    class ZXingScanner : public RefCounted {
        GDCLASS(ZXingScanner, RefCounted)

        private:
            String format_filter = "QRCode";
            bool try_harder = true;
            bool try_rotate = false;
            bool try_invert = false;
            bool pure_barcode = false;

            PackedByteArray _decode_bytes(const uint8_t *p_data, int p_width, int p_height, int p_row_stride, int p_pix_stride, int p_zxing_fmt) const;
        
        protected:
            static void _bind_methods();
        
        public:
            ZXingScanner() = default;
            ~ZXingScanner() override = default;
            
            void set_format_filter(const String &p_formats);
            String get_format_filter() const;

            void set_try_harder(bool p_enabled);
            bool get_try_harder() const;

            void set_try_rotate(bool p_enabled);
            bool get_try_rotate() const;

            void set_try_invert(bool p_enabled);
            bool get_try_invert() const;

            void set_pure_barcode(bool p_enabled);
            bool get_pure_barcode() const;

            PackedByteArray scan_image(const Ref<Image> &p_image, const Rect2i &p_region = Rect2i()) const;
            PackedByteArray scan_buffer(const PackedByteArray &p_buffer, int p_width, int p_height, Image::Format p_format, const Rect2i &p_region = Rect2i()) const;
    };
}