//#include <SFML/Graphics.hpp>
//#include <optional>
//#include <vector>
//#include <cmath>
//
//struct Ball
//{
//    sf::CircleShape shape;
//    sf::Vector2f velocity;
//    float radius;
//};
//
//float dot(sf::Vector2f a, sf::Vector2f b)
//{
//    return a.x * b.x + a.y * b.y;
//}
//
//float length(sf::Vector2f v)
//{
//    return std::sqrt(dot(v, v));
//}
//
//int main()
//{
//    sf::RenderWindow window(sf::VideoMode({ 900, 600 }), "SFML Ball Collision Test");
//    window.setFramerateLimit(60);
//
//    std::vector<Ball> balls;
//
//    auto addBall = [&](sf::Vector2f position, sf::Vector2f velocity, float radius, sf::Color color)
//        {
//            sf::CircleShape shape(radius);
//            shape.setOrigin({ radius, radius });
//            shape.setPosition(position);
//            shape.setFillColor(color);
//
//            balls.push_back({ shape, velocity, radius });
//        };
//
//    addBall({ 160.f, 120.f }, { 230.f, 160.f }, 30.f, sf::Color::Green);
//    addBall({ 420.f, 220.f }, { -180.f, 190.f }, 40.f, sf::Color::Cyan);
//    addBall({ 650.f, 420.f }, { -220.f, -150.f }, 35.f, sf::Color::Yellow);
//    addBall({ 280.f, 440.f }, { 170.f, -210.f }, 25.f, sf::Color::Magenta);
//
//    sf::Clock clock;
//
//    while (window.isOpen())
//    {
//        while (const std::optional event = window.pollEvent())
//        {
//            if (event->is<sf::Event::Closed>())
//                window.close();
//        }
//
//        float dt = clock.restart().asSeconds();
//        sf::Vector2u size = window.getSize();
//
//        for (Ball& ball : balls)
//        {
//            sf::Vector2f pos = ball.shape.getPosition();
//            pos += ball.velocity * dt;
//
//            if (pos.x - ball.radius < 0.f)
//            {
//                pos.x = ball.radius;
//                ball.velocity.x *= -1.f;
//            }
//            if (pos.x + ball.radius > size.x)
//            {
//                pos.x = size.x - ball.radius;
//                ball.velocity.x *= -1.f;
//            }
//            if (pos.y - ball.radius < 0.f)
//            {
//                pos.y = ball.radius;
//                ball.velocity.y *= -1.f;
//            }
//            if (pos.y + ball.radius > size.y)
//            {
//                pos.y = size.y - ball.radius;
//                ball.velocity.y *= -1.f;
//            }
//
//            ball.shape.setPosition(pos);
//        }
//
//        for (std::size_t i = 0; i < balls.size(); ++i)
//        {
//            for (std::size_t j = i + 1; j < balls.size(); ++j)
//            {
//                Ball& a = balls[i];
//                Ball& b = balls[j];
//
//                sf::Vector2f delta = b.shape.getPosition() - a.shape.getPosition();
//                float dist = length(delta);
//                float minDist = a.radius + b.radius;
//
//                if (dist > 0.f && dist < minDist)
//                {
//                    sf::Vector2f normal = delta / dist;
//                    float overlap = minDist - dist;
//
//                    a.shape.move(-normal * (overlap / 2.f));
//                    b.shape.move(normal * (overlap / 2.f));
//
//                    sf::Vector2f relativeVelocity = b.velocity - a.velocity;
//                    float speed = dot(relativeVelocity, normal);
//
//                    if (speed < 0.f)
//                    {
//                        a.velocity += normal * speed;
//                        b.velocity -= normal * speed;
//                    }
//                }
//            }
//        }
//
//        window.clear(sf::Color(25, 25, 30));
//
//        for (const Ball& ball : balls)
//            window.draw(ball.shape);
//
//        window.display();
//    }
//}