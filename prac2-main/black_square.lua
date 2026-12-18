while sdl.poll() and not sdl.key("Escape") do
    -- Сначала заливаем окно белым, затем рисуем квадрат по центру.
    sdl.color(255, 255, 255)
    sdl.clear()
    sdl.color(0, 0, 0)
    sdl.rect(220, 140, 200, 200)
    sdl.present()
    sdl.pause(16)
end
