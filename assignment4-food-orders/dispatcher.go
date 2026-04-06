package main

import (
	"log"
	"sync"
)

// fanIn merges all producer channels into a single channel.
func fanIn(chs []<-chan Order) <-chan Order {
	out := make(chan Order)
	var wg sync.WaitGroup
	wg.Add(len(chs))

	for _, c := range chs {
		go func(c <-chan Order) {
			defer wg.Done()
			for o := range c {
				out <- o
			}
		}(c)
	}

	go func() {
		wg.Wait()
		close(out)
	}()
	return out
}

// StartDispatcher routes orders to the correct zone channel based on food type.
// Once all producers signal DONE, it sends a "DONE" message to each zone and closes.
func StartDispatcher(in <-chan Order, zones map[string]chan Order, routing map[string]string, producerCount int) {
	doneCount := 0

	for order := range in {
		if order.OrderNumber == -1 {
			doneCount++
			if doneCount == producerCount {
				for _, zch := range zones {
					zch <- Order{FoodType: "DONE", OrderNumber: -1}
					close(zch)
				}
				return
			}
			continue
		}

		zoneName, ok := routing[order.FoodType]
		if !ok {
			log.Printf("WARNING: no routing rule for food type %q, dropping order", order.FoodType)
			continue
		}
		zch, ok := zones[zoneName]
		if !ok {
			log.Printf("WARNING: zone %q not found for food type %q, dropping order", zoneName, order.FoodType)
			continue
		}
		zch <- order
	}
}
