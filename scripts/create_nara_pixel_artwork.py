import os
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont

def create_pixel_nara_artwork(
    output_path="/home/zra/NARA/website/public/nara_pixel_hero.png",
    text="Nara",
    font_path="/tmp/Dela+GothicOne.ttf" if os.path.exists("/tmp/Dela+GothicOne.ttf") else "/tmp/Dela+Gothic+One.ttf",
    canvas_w=1200,
    canvas_h=675,
    pixel_scale=4  # 1200 / 4 = 300, 675 / 4 ~ 168 (grid resolution)
):
    grid_w = canvas_w // pixel_scale
    grid_h = canvas_h // pixel_scale

    # 1. Base Low-res Canvas
    # Color: #0000fe
    bg_color = (0, 0, 254)  # pure vibrant electric blue

    # Grid array
    # 0 = BG, 1 = Burst, 2 = Shadow (Black), 3 = Outline (Black), 4 = Fill (White)
    grid = np.zeros((grid_h, grid_w), dtype=np.uint8)

    # Render Text into separate high-res then downsample with threshold, or render at low-res
    # To get perfect chunky bubble letters with overlap:
    text_canvas_w = grid_w
    text_canvas_h = grid_h
    t_img = Image.new('L', (text_canvas_w, text_canvas_h), 0)
    t_draw = ImageDraw.Draw(t_img)

    # Find right font size
    font_size = 56
    try:
        font = ImageFont.truetype(font_path, font_size)
    except:
        font = ImageFont.truetype("/tmp/Mochiy+Pop+One.ttf", font_size)

    # Render each character with tight tracking to get overlapping bubble graffiti
    # In 'Zect', letters overlap slightly:
    chars = list(text)
    # Measure width
    char_widths = []
    for c in chars:
        bbox = font.getbbox(c)
        char_widths.append(bbox[2] - bbox[0])
    
    total_w = sum(char_widths) - int(len(chars) * 6)
    start_x = (grid_w - total_w) // 2 - 10
    start_y = (grid_h - font_size) // 2 - 2

    cur_x = start_x
    for c in chars:
        t_draw.text((cur_x, start_y), c, font=font, fill=255)
        bbox = font.getbbox(c)
        cur_x += (bbox[2] - bbox[0]) - 5  # 5px overlap!

    # Apply forward shear / italic slant (12 degrees)
    # Affine matrix: x' = x + tan(alpha) * (y_center - y)
    shear_angle = -0.16  # tilt forward
    t_arr = np.array(t_img)
    sheared = np.zeros_like(t_arr)
    cy = grid_h // 2
    for y in range(grid_h):
        shift = int((cy - y) * shear_angle)
        for x in range(grid_w):
            src_x = x - shift
            if 0 <= src_x < grid_w and t_arr[y, src_x] > 100:
                sheared[y, x] = 255

    # Threshold for solid 1-bit pixel art
    text_mask = sheared > 120

    # 2. Dilation helper for black outline and extrusion
    def dilate_mask(m, r=2):
        out = m.copy()
        for dy in range(-r, r + 1):
            for dx in range(-r, r + 1):
                if dx * dx + dy * dy <= r * r + 1:
                    src_y1 = max(0, -dy)
                    src_y2 = min(grid_h, grid_h - dy)
                    dst_y1 = max(0, dy)
                    dst_y2 = min(grid_h, grid_h + dy)
                    src_x1 = max(0, -dx)
                    src_x2 = min(grid_w, grid_w - dx)
                    dst_x1 = max(0, dx)
                    dst_x2 = min(grid_w, grid_w + dx)
                    out[dst_y1:dst_y2, dst_x1:dst_x2] |= m[src_y1:src_y2, src_x1:src_x2]
        return out

    # Outline radius: 3 pixel units
    outline_mask = dilate_mask(text_mask, r=3)

    # 3D block extrusion / drop shadow: offset (+dx, +dy) downwards and right
    shadow_mask = np.zeros_like(text_mask)
    extrusion_steps = 7  # 7 pixel steps down-right
    for s in range(1, extrusion_steps + 1):
        sy = s
        sx = int(s * 1.0)
        src_y1 = max(0, -sy)
        src_y2 = min(grid_h, grid_h - sy)
        dst_y1 = max(0, sy)
        dst_y2 = min(grid_h, grid_h + sy)
        src_x1 = max(0, -sx)
        src_x2 = min(grid_w, grid_w - sx)
        dst_x1 = max(0, sx)
        dst_x2 = min(grid_w, grid_w + sx)
        shadow_mask[dst_y1:dst_y2, dst_x1:dst_x2] |= outline_mask[src_y1:src_y2, src_x1:src_x2]

    # Combine outline & shadow
    full_black = outline_mask | shadow_mask

    # 3. Action Burst Lines (Spike explosion behind the text)
    burst_mask = np.zeros((grid_h, grid_w), dtype=bool)

    # Top-Left burst spikes
    burst_tl_points = [
        # (center_x, center_y) to (tip_x, tip_y)
        [(start_x + 10, start_y + 15), (start_x - 30, start_y - 25), (start_x - 10, start_y - 10)],
        [(start_x - 5, start_y + 20), (start_x - 45, start_y + 2), (start_x - 12, start_y + 35)],
        [(start_x - 5, start_y + 35), (start_x - 40, start_y + 45), (start_x + 5, start_y + 45)],
        [(start_x + 10, start_y - 5), (start_x - 15, start_y - 45), (start_x + 25, start_y - 20)],
        [(start_x + 30, start_y - 10), (start_x + 25, start_y - 50), (start_x + 45, start_y - 15)],
    ]

    # Bottom-Right burst spikes
    end_x = cur_x
    end_y = start_y + font_size
    burst_br_points = [
        [(end_x - 15, end_y - 5), (end_x + 35, end_y + 20), (end_x - 5, end_y + 25)],
        [(end_x - 35, end_y + 5), (end_x + 10, end_y + 45), (end_x - 20, end_y + 25)],
        [(end_x - 55, end_y + 10), (end_x - 40, end_y + 48), (end_x - 60, end_y + 25)],
        [(end_x + 5, end_y - 25), (end_x + 45, end_y - 15), (end_x + 10, end_y + 5)],
        [(end_x + 10, end_y - 40), (end_x + 50, end_y - 45), (end_x + 15, end_y - 15)],
    ]

    # Draw jagged pixel lines
    def draw_pixel_line(mask, p1, p2):
        x0, y0 = int(p1[0]), int(p1[1])
        x1, y1 = int(p2[0]), int(p2[1])
        dx = abs(x1 - x0)
        dy = abs(y1 - y0)
        sx = 1 if x0 < x1 else -1
        sy = 1 if y0 < y1 else -1
        err = dx - dy
        while True:
            if 0 <= y0 < grid_h and 0 <= x0 < grid_w:
                mask[y0, x0] = True
                # Make 1px step
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * err
            if e2 > -dy:
                err -= dy
                x0 += sx
            if e2 < dx:
                err += dx
                y0 += sy

    for spike in burst_tl_points + burst_br_points:
        for i in range(len(spike) - 1):
            draw_pixel_line(burst_mask, spike[i], spike[i + 1])

    # 4. Pixel 4-Point Stars
    def draw_pixel_star(arr, cx, cy, radius=5, color=(0, 0, 0)):
        # 4-point diamond star in pixel art
        for r in range(radius + 1):
            # top, bottom, left, right points
            for y in range(cy - radius, cy + radius + 1):
                for x in range(cx - radius, cx + radius + 1):
                    # diamond equation: |x - cx|^0.5 + |y - cy|^0.5 or concave star
                    dx = abs(x - cx)
                    dy = abs(y - cy)
                    if dx == 0 and dy <= radius:
                        if 0 <= y < grid_h and 0 <= x < grid_w:
                            arr[y, x] = color
                    elif dy == 0 and dx <= radius:
                        if 0 <= y < grid_h and 0 <= x < grid_w:
                            arr[y, x] = color
                    elif dx + dy <= radius * 0.7:
                        if 0 <= y < grid_h and 0 <= x < grid_w:
                            arr[y, x] = color

    # Assemble RGBA image at low-res
    art_arr = np.zeros((grid_h, grid_w, 4), dtype=np.uint8)
    art_arr[:, :] = [0, 0, 254, 255]  # Solid Blue #0000fe

    # Layer 1: Burst Lines (White)
    art_arr[burst_mask] = [255, 255, 255, 255]

    # Layer 2: Black Outline & 3D Shadow
    art_arr[full_black] = [0, 0, 0, 255]

    # Layer 3: White Letter Fill
    art_arr[text_mask] = [255, 255, 255, 255]

    # Layer 4: Stars
    # Black stars
    star_positions_black = [
        (start_x - 38, start_y + 10),
        (start_x + 120, start_y - 48),
        (end_x + 45, start_y + 35),
        (start_x - 15, end_y + 35),
    ]
    for sx, sy in star_positions_black:
        draw_pixel_star(art_arr, sx, sy, radius=4, color=(0, 0, 0, 255))

    # White stars
    star_positions_white = [
        (end_x + 40, start_y - 45),
        (start_x - 45, end_y + 30),
        (end_x + 50, end_y + 40),
        (end_x + 30, start_y - 30)
    ]
    for sx, sy in star_positions_white:
        draw_pixel_star(art_arr, sx, sy, radius=4, color=(255, 255, 255, 255))

    # Convert to PIL Image & Upscale using Nearest Neighbor
    low_img = Image.fromarray(art_arr, mode='RGBA')
    upscaled = low_img.resize((canvas_w, canvas_h), Image.NEAREST)

    # 5. High-Resolution Crisp Typography Overlay (Japanese Text, Annotations & Badges)
    draw_hi = ImageDraw.Draw(upscaled)

    # Load high-res fonts
    try:
        font_jp = ImageFont.truetype("/tmp/Mochiy+Pop+One.ttf", 15)
        font_sub = ImageFont.truetype("/tmp/Mochiy+Pop+One.ttf", 11)
        font_badge = ImageFont.truetype("/tmp/Mochiy+Pop+One.ttf", 18)
    except:
        font_jp = ImageFont.load_default()
        font_sub = ImageFont.load_default()
        font_badge = ImageFont.load_default()

    # A. Top Center Hashtag / Tagline
    tag_text = "# いいねしてくれた貴方の名前で作字します"
    tag_bbox = draw_hi.textbbox((0, 0), tag_text, font=font_jp)
    tag_w = tag_bbox[2] - tag_bbox[0]
    draw_hi.text(((canvas_w - tag_w) // 2, 70), tag_text, font=font_jp, fill=(255, 255, 255))

    # B. Pointer Annotation at Top-Right
    ptr_x = canvas_w - 260
    ptr_y = 120
    # Angled connector line
    draw_hi.line([(ptr_x - 60, ptr_y + 70), (ptr_x - 20, ptr_y + 20), (ptr_x + 70, ptr_y + 20)], fill=(255, 255, 255), width=1)
    draw_hi.line([(ptr_x - 20, ptr_y + 20), (ptr_x - 20, ptr_y + 48), (ptr_x + 70, ptr_y + 48)], fill=(255, 255, 255), width=1)
    draw_hi.text((ptr_x + 75, ptr_y + 12), "— NARA", font=font_sub, fill=(255, 255, 255))
    draw_hi.text((ptr_x + 75, ptr_y + 40), "@nara.my.id", font=font_sub, fill=(255, 255, 255))

    # C. Bottom Center Tagline & Badge
    sub_text = "✦  Nara Studio いいねありがとうございました！  ✦"
    sub_bbox = draw_hi.textbbox((0, 0), sub_text, font=font_sub)
    sub_w = sub_bbox[2] - sub_bbox[0]
    sub_y = canvas_h - 85
    draw_hi.text(((canvas_w - sub_w) // 2, sub_y), sub_text, font=font_sub, fill=(255, 255, 255))

    # Badge: [ 奈良 ] (or [ 核 ])
    badge_text = "【 奈良 】"
    b_bbox = draw_hi.textbbox((0, 0), badge_text, font=font_badge)
    b_w = b_bbox[2] - b_bbox[0]
    draw_hi.text(((canvas_w - b_w) // 2, sub_y + 22), badge_text, font=font_badge, fill=(255, 255, 255))

    # Save final image
    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    upscaled.save(output_path)
    print(f"Artwork saved successfully to: {output_path}")

if __name__ == "__main__":
    create_pixel_nara_artwork()
