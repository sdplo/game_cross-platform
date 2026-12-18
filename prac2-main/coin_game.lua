local width, height = 640, 480
local x, y = 40, 40
local size, speed = 28, 4
local coin_size = 16
local coins = {
    {x = 160, y = 46},
    {x = 520, y = 80},
    {x = 310, y = 210},
    {x = 100, y = 370},
    {x = 495, y = 370}
}

while sdl.poll() and not sdl.key("Escape") do
    if #coins > 0 then
        if sdl.key("Left")  then x = x - speed end
        if sdl.key("Right") then x = x + speed end
        if sdl.key("Up")    then y = y - speed end
        if sdl.key("Down")  then y = y + speed end

        -- Квадрат остаётся целиком внутри окна.
        x = math.max(0, math.min(x, width - size))
        y = math.max(0, math.min(y, height - size))

        -- Идём с конца, чтобы удаление монеты не сбило индексы.
        for i = #coins, 1, -1 do
            local coin = coins[i]
            if x < coin.x + coin_size and x + size > coin.x
                and y < coin.y + coin_size and y + size > coin.y then
                table.remove(coins, i)
            end
        end
    end

    if #coins == 0 then
        sdl.color(32, 105, 55)
    else
        sdl.color(28, 35, 48)
    end
    sdl.clear()

    sdl.color(255, 210, 45)
    for _, coin in ipairs(coins) do
        sdl.rect(coin.x, coin.y, coin_size, coin_size)
    end

    sdl.color(75, 181, 255)
    sdl.rect(x, y, size, size)
    sdl.present()
    sdl.pause(16)
end
