#include "refresh.h"
#include "uidevice.h" // use gEnabledDevices[] directly, bit weird
#include "util/jsonbuf.h"
#include "sources/source.h"

#ifdef MESSAGE_DEBUG
  #define QUEUE_MESSAGE_DEBUG
#endif

//
//
//

RefreshHandler gRefreshHandler;

//
//
//

MessageHandler* RefreshMessage::GetHandler()
{
  return &gRefreshHandler;
}

//
//
//

RefreshHandler::RefreshHandler()
{
  #ifdef LAZY_START
  mSecondsSinceRefresh = 1000.0f; // refresh immediately!
  #endif
}

void RefreshHandler::Queue()
{
  std::lock_guard<std::mutex> lock(mDataMutex);
  if (mData.mState == State::Idle)
    _Queue();
  else
    printf("refresh: ignored - busy\n");
}

void RefreshHandler::_Queue()
{
  assert(mData.mState == State::Idle);
  mData.mState = State::WaitingForThread;

  #ifdef QUEUE_MESSAGE_DEBUG
  printf("refresh: queued\n");
  #endif

  Worker::QueueMessage(new RefreshMessage);

  for(UIDevice& enabledDevice : gEnabledDevices)
    enabledDevice.SetRefreshing(true);
}

bool RefreshHandler::HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
  {
    std::lock_guard<std::mutex> lock(mDataMutex);
    assert(mData.mState == State::WaitingForThread);
    mData.mState = State::BuildingResults;
  }

  #ifdef QUEUE_MESSAGE_DEBUG
  printf("refresh: started\n");
  #endif

  std::vector<Device*> newDevices;
  for(Source* source : *mSources) // TODO: read is outside a mutex lock
    source->Populate(workerData.mJsonBuf, newDevices);

  {
    std::lock_guard<std::mutex> lock(mDataMutex);
    mData.mNewDevices = newDevices;
    mData.mState = State::ResultsWaiting;
    mData.mValid = (Worker::HasPendingMessages() == false); // fetch state before anything else processed
  }

  #ifdef QUEUE_MESSAGE_DEBUG
  printf("refresh: finished\n");
  #endif

  return true;
}

// called once per second
bool RefreshHandler::Tick()
{
  bool applyRefresh = false;

  std::lock_guard<std::mutex> lock(mDataMutex);
  printf("refresh: Tick() state=%d\n", mData.mState);
  if (mData.mState == State::ResultsWaiting)
  {
    // interacting with a widget while a refresh is active means that when the refresh completes
    // it will apply a ui update changing the widget state back to data which is potentially stale.
    // we could
    // - apply filtering, skip the apply for any devices in the queue
    // - reapply the ui update when the message completes anyway (fiddly)
    // for now, we'll go for the simple option and ignore the apply, another will be along soon enough
    bool applyResults = mData.mValid;

    #ifdef QUEUE_MESSAGE_DEBUG
    printf("refresh: %s\n", applyResults ? "applying" : "skip apply - messages pending");
    #endif

    for(Device* newDevice : mData.mNewDevices)
    {
      if (applyResults)
      {
        // if this is a known device
        #ifdef LAZY_START
        // ignore FindDeviceForID() and read gEnabledDevices[] directly
        UIDevice* oldEnabledDevice = nullptr;
        for(UIDevice& oldDevice : gEnabledDevices)
        {
          // get value set in InitEnabledDevices
          std::string oldDeviceName = oldDevice.mDevice->mIDStr;
          // match using same logic as GetFriendlyNameIfEnabled() 
          // calls in original InitEnabledDevices() code
          // TODO: multiple keys is bad
          if (newDevice->mIDStr == oldDeviceName || newDevice->mName == oldDeviceName)
            oldEnabledDevice = &oldDevice;
        }
        /*printf("refresh: data available for (%s/%s) oldEnabledDevice=%p\n", 
          newDevice->mIDStr.c_str(),
          newDevice->mName.c_str(),
          oldEnabledDevice);*/
        if (oldEnabledDevice)
        #else
        if (UIDevice* oldEnabledDevice = FindDeviceForID(newDevice->mIDInt))
        #endif
        {
          /*printf("updating device!\n");*/

          // tell the source to update the devices state from the new state
          Device* oldDevice = oldEnabledDevice->mDevice;
          oldDevice->UpdateStateFrom(*newDevice);

          // re-fetch the ui state
          UIState uiState;
          uiState.mText = oldDevice->mName;
          oldDevice->GetState(uiState);

          // apply it
          oldEnabledDevice->WriteStateToUI(uiState, true);
        }
      }

      // delete the temp device
      delete newDevice;
    }

    mData.mNewDevices.clear();
    mData.mState = State::Idle;
    mSecondsSinceRefresh = 0;

    for(UIDevice& enabledDevice : gEnabledDevices)
      enabledDevice.SetRefreshing(false);

    #ifdef QUEUE_MESSAGE_DEBUG
    printf("refresh: applied\n");
    #endif
  }
  else if (mData.mState == State::Idle)
  {
    if (++mSecondsSinceRefresh >= 10.0f)
    {
      mSecondsSinceRefresh = 0;
      _Queue();

      applyRefresh = true;
    }
  }

  return applyRefresh;
}
