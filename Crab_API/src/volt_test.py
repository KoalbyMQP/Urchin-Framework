import time
import os

from Crab import Crab, TicketType
from HerkuleX import HerkuleX, JogLedColor, HerkulexModel, HerkuleXCommandNames
from Reaction import Reaction
from Bridge import Bridge




def main() -> None:
    #test = Crab("bridge.toml",True)
    test = Crab("bridge.toml",False)

    time.sleep(3)

    last_executed_time = 0

    while True:
        # prints  voltage every 5 seconds
        #if time.time() - last_executed_time >= 5:
        #    os.system("clear")
        #    test.GetHealth("VoltCheck")
        #    #print("should print here")
        #    #test.VoltCheck(18)
        #    print('\n')
        #    last_executed_time = time.time()


        command1 = HerkuleX.MoveOne("Test", float(23), 40, JogLedColor.LED_BLUE)
        command2 = HerkuleX.MoveOne("Test2", float(23), 40, JogLedColor.LED_BLUE)
        ticket = test.send(TicketType.Asynchronous,[command1, command2],None,False)
        print("Main:ticket" + str(ticket))

        command1 = HerkuleX.MoveOne("Test", float(-23), 40, JogLedColor.LED_RED)
        command2 = HerkuleX.MoveOne("Test2", float(-23), 40, JogLedColor.LED_RED)
        ticket = test.send(TicketType.Asynchronous,[command1, command2],None,False)
        print("Main:ticket" + str(ticket))


if __name__ == '__main__':
    # cProfile.run("main()")
    main()
