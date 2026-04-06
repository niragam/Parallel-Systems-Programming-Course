package main

import (
	"sync"
	"sync/atomic"
	"time"
)

var (
	completedOrders   []Order
	completedOrdersMu sync.Mutex

	allDone atomic.Bool
)

// StartZoneManager processes orders using a token pool to limit concurrency.
func StartZoneManager(zoneName string, zoneChan <-chan Order, tokens chan struct{}, wg *sync.WaitGroup, totalZones int, zonesDone *atomic.Int32) {
	defer wg.Done()

	var localWG sync.WaitGroup

	for order := range zoneChan {
		if order.FoodType == "DONE" && order.OrderNumber == -1 {
			break
		}

		localWG.Add(1)
		tokens <- struct{}{} // Acquire a token

		go func(o Order) {
			defer localWG.Done()
			defer func() { <-tokens }()

			time.Sleep(100 * time.Millisecond)
			completedOrdersMu.Lock()
			completedOrders = append(completedOrders, o)
			completedOrdersMu.Unlock()
		}(order)
	}

	localWG.Wait()

	if int(zonesDone.Add(1)) == totalZones {
		allDone.Store(true)
	}
}
