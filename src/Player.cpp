#include "LevelData.h"
#include "Player.h"
#include "IGameWorld.h"
#include "SDL3/SDL_keyboard.h"
#include "SDL3/SDL_scancode.h"
#include <SDL3/SDL_log.h>
#include <algorithm>
#include <cmath>
#include <memory>

void Player::update(float deltaTime) {
    const bool* keys = SDL_GetKeyboardState(NULL);
    bool left = keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A];
    bool right = keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D];
    bool jump = keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_SPACE];
    input.x = 0;
    if (left) {
        input.x -= 1;
    }
    if (right) {
        input.x += 1;
    }
    if (jump) {
        if (coyoteTimer > 0.0f) {
            coyoteTimer = 0.0f;
            jumpTimer = jumpTime;
        }
    } else {
        jumpTimer = 0.0f;
    }

    // Gravity & terminal velocity
    velocity.y = std::max(velocity.y - gravity * deltaTime, -terminalVelocity);

    // Jumping
    if (jumpTimer > 0.0f) {
        velocity.y = jumpSpeed;
    }

    // Horizontal movement with acceleration
    float targetVelocityX = input.x * speed;
    float velocityDifference = velocity.x - targetVelocityX;
    float accelerationMultiplier = (coyoteTimer > 0) ? 1.0f : 0.75f; // coyoteTimer > 0 means on ground
    float maxAcceleration = accelerationMultiplier * speed / accelerationTime * deltaTime;

    if (std::fabs(velocityDifference) < maxAcceleration) {
        velocity.x = targetVelocityX; // Snap to target if within acceleration range
    } else {
        velocity.x += maxAcceleration * ((velocityDifference > 0) ? -1 : 1); // Move towards target
    }

    // Keep track of if the movement this frame kills us or completes the level.
    bool levelComplete = false;
    bool dead = false;

    // Keep track of remaining time to handle multiple collisions in one frame
    float remainingTime = deltaTime;
    while (remainingTime > 0.0f) {
        std::vector<Collision> collisions;
        Vector2 normal;
        float time;
        if (game) { // Sanity check
            collisions = game->checkCollisions(*this);
        }
        if (!collisions.empty() && (time = collisions[0].time) < remainingTime) {
            float shortestDistance = INFINITY;
            normal = collisions[0].normal;

            for (Collision collision : collisions) {
                std::shared_ptr<GameObject> other = collision.other.lock();
                if (other->tags & Tags::End) {
                    levelComplete = true;
                } if (other->tags & Tags::Kill) {
                    dead = true;
                }

                // Find the closest point on the other object to this object
                float left = other->transform.position.x - other->transform.scale.x / 2;
                float right = other->transform.position.x + other->transform.scale.x / 2;
                float bottom = other->transform.position.y - other->transform.scale.y / 2;
                float top = other->transform.position.y + other->transform.scale.y / 2;
                Vector2 pos = {
                    std::clamp(transform.position.x, left, right),
                    std::clamp(transform.position.y, bottom, top)
                };
                // Use the shortest distance object for normal vector
                float distance = (pos - transform.position).magnitude();
                if (distance < shortestDistance) {
                    shortestDistance = distance;
                    normal = collision.normal;
                }
            }

            // Move up to the collision
            transform.position += velocity * time;
            remainingTime -= time;

            // Reflect velocity based on collision normal
            if (normal.y < 0) {
                jumpTimer = 0.0f; // Cancel jump if hitting head
            } else if (normal.y > 0) {
                coyoteTimer = coyoteTime; // Reset coyote timer when landing
            }
            // Remove component of velocity in direction of normal
            velocity -= normal * normal.dot(velocity);

            // Correct for floating point errors putting you in blocks
            // Uses MTV to just move you to the closest edge
            for (Collision collision : collisions) {
                std::shared_ptr<GameObject> other = collision.other.lock();
                Vector2 mtv = computeMTV(*other);
                transform.position += mtv;
            }
        } else {
            // No collision, move the full remaining time
            transform.position += velocity * remainingTime;
            remainingTime = 0.0f;
        }
    }

    // If killed during the frame, respawn. If complete level, do proper steps.
    // If killed and complete level at same time, death takes priority
    if (dead) respawn();
    else if (levelComplete) game->completeLevel();

    // Update timers
    jumpTimer -= deltaTime;
    coyoteTimer -= deltaTime;
}

void Player::setStartPosition(Vector2 pos) {
    startPosition = pos;
}

void Player::respawn() {
    transform.position = startPosition;
    velocity = {0, 0};
    coyoteTimer = 0.0f;
    jumpTimer = 0.0f;
}
