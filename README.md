# team-10

Team members: Alex Lee (14223861), Jason Zhao (36658664), Shadi Rezaeikeramati (71321491), Atsuhiro Shirakaki (95908331), Yuto Kikuta(32572265)

# M1 interpolation implementation

We implemented linear interpolation by creating a lerp method that performs the interpolation calculation. This method takes three parameters: the starting position, the target position, and time. Once the lerp function was working, we integrated it into the Step method in world_system.cpp to update item movement. Within this method, we use the sine function to generate a smooth, sinusoidal time variable. By passing this time value into the lerp function, we achieved a linear up-and-down movement for the item.

# Sources

We used Chat GPT to help generate images and assets for milestone 0. We talked with the TA and he said AI generated images are okay as long as we source the AI platform. These assets where only used for the milestone document.
https://chatgpt.com/

Prompts used:
"give me a background image for a cyberpunk platformer. the lighting should be dim because it is the background image"
"create female and male versions of the main character"
"give me some pixel art robotic enemies"
"give me a background for the video game for the desert dystopia cyberpunk level. it should be indoors like the cyberpunk. This should still be inside a laboratory but this laboratory is run down due to the lack of humans"
"give me the background for the underwater cyberpunk dystopian level"
"give me pixel art of enemies in the underwater cyberpunk level"
"give me the background for the overgrown nature cyberpunk level"

Game asset: \
https://ansimuz.itch.io/warped-city \
https://vivicat.itch.io/robot-dog-sprite-sheet \
https://foozlecc.itch.io/sci-fi-lab-droids \
https://ansimuz.itch.io/gothicvania-patreon-collection \
https://slashdashgamesstudio.itch.io/cave-background-assets \ 
https://frostwindz.itch.io/pixel-art-fantasy-ice-castle-parallax-background \
https://littlesmith.itch.io/post-apocalyptic-background \
https://www.freepik.com/free-vector/red-flames_797089.htm#fromView=search&page=1&position=16&uuid=650f1572-996d-4233-8676-6d75e03afe4b&query=fire
https://www.flaticon.com/free-icon/invisibility_4061557?term=invisibility&page=1&position=42&origin=search&related_id=4061557
https://www.flaticon.com/free-icon/attack_8989486?term=attack+up&page=1&position=1&origin=search&related_id=8989486
https://www.flaticon.com/free-icon/arrows_8145766?term=speed+up&page=1&position=8&origin=search&related_id=8145766

# Bug Report Drive
https://drive.google.com/drive/folders/1GZBoPLqALKZqfvZbwpKAOo5RyyPOHXu6?usp=drive_link
